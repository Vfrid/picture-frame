// Adapted from Waveshare ESP32-S3-Touch-LCD-7 08_DrawColorBar (Apache-2.0).
#include "waveshare_lcd_port.h"
#include "frame_transition.h"
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <esp_lcd_panel_rgb.h>
#include <esp_heap_caps.h>


using namespace esp_panel::drivers;
static LCD *frame_lcd = nullptr;
static uint16_t *frame_buffers[2] = {nullptr, nullptr};
static int visible_buffer = 0;
static bool photo_visible = false;
static bool sync_ok = true;
static StaticSemaphore_t vsync_storage;
static SemaphoreHandle_t vsync_events = nullptr;

// Native VSYNC is used rather than the library's refresh-finish callback, whose
// meaning differs between ESP-IDF versions and bounce-buffer configurations.
static bool IRAM_ATTR on_frame_vsync(esp_lcd_panel_handle_t,
                                    const esp_lcd_rgb_panel_event_data_t *, void *)
{
    BaseType_t wake = pdFALSE;
    xSemaphoreGiveFromISR(vsync_events, &wake);
    return wake == pdTRUE;
}

// Wait across two fresh scan boundaries before recycling the old front buffer.
// This covers an event racing with the switch and the driver's bounce prefetch.
static bool present_buffer(int index)
{
    while (xSemaphoreTake(vsync_events, 0) == pdTRUE) {}
    if (!frame_lcd->switchFrameBufferTo(frame_buffers[index])) {
        sync_ok = false;
        Serial.println("Display buffer switch failed. Press RESET before trying again.");
        return false;
    }
    for (int count = 0; count < 2; ++count) {
        if (xSemaphoreTake(vsync_events, pdMS_TO_TICKS(500)) != pdTRUE) {
            sync_ok = false; // Do not risk overwriting a buffer still being scanned.
            Serial.println("Display sync timeout. Press RESET before trying again.");
            return false;
        }
    }
    visible_buffer = index;
    return true;
}

static LCD *create_lcd_without_config(void)
{
    BusRGB *bus = new BusRGB(
#if EXAMPLE_LCD_RGB_DATA_WIDTH == 8
        /* 8-bit RGB IOs */
        EXAMPLE_LCD_RGB_IO_DATA0, EXAMPLE_LCD_RGB_IO_DATA1, EXAMPLE_LCD_RGB_IO_DATA2, EXAMPLE_LCD_RGB_IO_DATA3,
        EXAMPLE_LCD_RGB_IO_DATA4, EXAMPLE_LCD_RGB_IO_DATA5, EXAMPLE_LCD_RGB_IO_DATA6, EXAMPLE_LCD_RGB_IO_DATA7,
        EXAMPLE_LCD_RGB_IO_HSYNC, EXAMPLE_LCD_RGB_IO_VSYNC, EXAMPLE_LCD_RGB_IO_PCLK, EXAMPLE_LCD_RGB_IO_DE,
        EXAMPLE_LCD_RGB_IO_DISP,
        /* RGB timings */
        EXAMPLE_LCD_RGB_TIMING_FREQ_HZ, EXAMPLE_LCD_WIDTH, EXAMPLE_LCD_HEIGHT,
        EXAMPLE_LCD_RGB_TIMING_HPW, EXAMPLE_LCD_RGB_TIMING_HBP, EXAMPLE_LCD_RGB_TIMING_HFP,
        EXAMPLE_LCD_RGB_TIMING_VPW, EXAMPLE_LCD_RGB_TIMING_VBP, EXAMPLE_LCD_RGB_TIMING_VFP
#elif EXAMPLE_LCD_RGB_DATA_WIDTH == 16
        /* 16-bit RGB IOs */
        EXAMPLE_LCD_RGB_IO_DATA0, EXAMPLE_LCD_RGB_IO_DATA1, EXAMPLE_LCD_RGB_IO_DATA2, EXAMPLE_LCD_RGB_IO_DATA3,
        EXAMPLE_LCD_RGB_IO_DATA4, EXAMPLE_LCD_RGB_IO_DATA5, EXAMPLE_LCD_RGB_IO_DATA6, EXAMPLE_LCD_RGB_IO_DATA7,
        EXAMPLE_LCD_RGB_IO_DATA8, EXAMPLE_LCD_RGB_IO_DATA9, EXAMPLE_LCD_RGB_IO_DATA10, EXAMPLE_LCD_RGB_IO_DATA11,
        EXAMPLE_LCD_RGB_IO_DATA12, EXAMPLE_LCD_RGB_IO_DATA13, EXAMPLE_LCD_RGB_IO_DATA14, EXAMPLE_LCD_RGB_IO_DATA15,
        EXAMPLE_LCD_RGB_IO_HSYNC, EXAMPLE_LCD_RGB_IO_VSYNC, EXAMPLE_LCD_RGB_IO_PCLK, EXAMPLE_LCD_RGB_IO_DE,
        EXAMPLE_LCD_RGB_IO_DISP,
        /* RGB timings */
        EXAMPLE_LCD_RGB_TIMING_FREQ_HZ, EXAMPLE_LCD_WIDTH, EXAMPLE_LCD_HEIGHT,
        EXAMPLE_LCD_RGB_TIMING_HPW, EXAMPLE_LCD_RGB_TIMING_HBP, EXAMPLE_LCD_RGB_TIMING_HFP,
        EXAMPLE_LCD_RGB_TIMING_VPW, EXAMPLE_LCD_RGB_TIMING_VBP, EXAMPLE_LCD_RGB_TIMING_VFP
#endif
    );

    /**
     * Take `ST7262` as an example, the following is the actual code after macro expansion:
     *      LCD_ST7262(bus, 24, -1);
     */
    return new EXAMPLE_LCD_CLASS(
        EXAMPLE_LCD_NAME, bus, EXAMPLE_LCD_WIDTH, EXAMPLE_LCD_HEIGHT, EXAMPLE_LCD_COLOR_BITS, EXAMPLE_LCD_RST_IO
    );
}

static LCD *create_lcd_with_config(void)
{
    BusRGB::Config bus_config = {
        .refresh_panel = BusRGB::RefreshPanelPartialConfig{
            .pclk_hz = EXAMPLE_LCD_RGB_TIMING_FREQ_HZ,
            .h_res = EXAMPLE_LCD_WIDTH,
            .v_res = EXAMPLE_LCD_HEIGHT,
            .hsync_pulse_width = EXAMPLE_LCD_RGB_TIMING_HPW,
            .hsync_back_porch = EXAMPLE_LCD_RGB_TIMING_HBP,
            .hsync_front_porch = EXAMPLE_LCD_RGB_TIMING_HFP,
            .vsync_pulse_width = EXAMPLE_LCD_RGB_TIMING_VPW,
            .vsync_back_porch = EXAMPLE_LCD_RGB_TIMING_VBP,
            .vsync_front_porch = EXAMPLE_LCD_RGB_TIMING_VFP,
            .data_width = EXAMPLE_LCD_RGB_DATA_WIDTH,
            .bits_per_pixel = EXAMPLE_LCD_RGB_COLOR_BITS,
            .bounce_buffer_size_px = EXAMPLE_LCD_RGB_BOUNCE_BUFFER_SIZE,
            .hsync_gpio_num = EXAMPLE_LCD_RGB_IO_HSYNC,
            .vsync_gpio_num = EXAMPLE_LCD_RGB_IO_VSYNC,
            .de_gpio_num = EXAMPLE_LCD_RGB_IO_DE,
            .pclk_gpio_num = EXAMPLE_LCD_RGB_IO_PCLK,
            .disp_gpio_num = EXAMPLE_LCD_RGB_IO_DISP,
            .data_gpio_nums = {
                EXAMPLE_LCD_RGB_IO_DATA0, EXAMPLE_LCD_RGB_IO_DATA1, EXAMPLE_LCD_RGB_IO_DATA2, EXAMPLE_LCD_RGB_IO_DATA3,
                EXAMPLE_LCD_RGB_IO_DATA4, EXAMPLE_LCD_RGB_IO_DATA5, EXAMPLE_LCD_RGB_IO_DATA6, EXAMPLE_LCD_RGB_IO_DATA7,
#if EXAMPLE_LCD_RGB_DATA_WIDTH > 8
                EXAMPLE_LCD_RGB_IO_DATA8, EXAMPLE_LCD_RGB_IO_DATA9, EXAMPLE_LCD_RGB_IO_DATA10, EXAMPLE_LCD_RGB_IO_DATA11,
                EXAMPLE_LCD_RGB_IO_DATA12, EXAMPLE_LCD_RGB_IO_DATA13, EXAMPLE_LCD_RGB_IO_DATA14, EXAMPLE_LCD_RGB_IO_DATA15,
#endif
            },
        },
    };
    LCD::Config lcd_config = {
        .device = LCD::DevicePartialConfig{
            .reset_gpio_num = EXAMPLE_LCD_RST_IO,
            .bits_per_pixel = EXAMPLE_LCD_COLOR_BITS,
        },
        .vendor = LCD::VendorPartialConfig{
            .hor_res = EXAMPLE_LCD_WIDTH,
            .ver_res = EXAMPLE_LCD_HEIGHT,
        },
    };

    /**
     * Take `ST7262` as an example, the following is the actual code after macro expansion:
     *      LCD_ST7262(bus_config, lcd_config);
     */
    return new EXAMPLE_LCD_CLASS(EXAMPLE_LCD_NAME, bus_config, lcd_config);
}

// Function to initialize the LCD
void waveshare_lcd_init(void)
{

#if EXAMPLE_LCD_ENABLE_CREATE_WITH_CONFIG
    Serial.println("Initializing \"RGB\" LCD with config");
    auto lcd = create_lcd_with_config();
#else
    Serial.println("Initializing \"RGB\" LCD without config");
    auto lcd = create_lcd_without_config();
#endif

    // Configure bounce buffer to avoid screen drift
    auto bus = static_cast<BusRGB *>(lcd->getBus());
    bus->configRGB_BounceBufferSize(EXAMPLE_LCD_RGB_BOUNCE_BUFFER_SIZE); // Set bounce buffer to avoid screen drift

    if (!lcd->configFrameBufferNumber(2)) {
        Serial.println("Could not configure two display buffers");
        return;
    }
    vsync_events = xSemaphoreCreateCountingStatic(8, 0, &vsync_storage);
    if (!vsync_events) {
        Serial.println("Could not create display sync semaphore");
        return;
    }
    lcd->init();
    lcd->reset();
    assert(lcd->begin());
    if (lcd->getBasicAttributes().basic_bus_spec.isFunctionValid(LCD::BasicBusSpecification::FUNC_DISPLAY_ON_OFF)) {
        lcd->setDisplayOnOff(true);
    }

    frame_lcd = lcd;
    frame_buffers[0] = static_cast<uint16_t *>(lcd->getFrameBufferByIndex(0));
    frame_buffers[1] = static_cast<uint16_t *>(lcd->getFrameBufferByIndex(1));
    if (!frame_buffers[0] || !frame_buffers[1]) {
        frame_lcd = nullptr;
        Serial.println("Display frame buffers unavailable. Check OPI PSRAM.");
        return;
    }
    memset(frame_buffers[0], 0, FRAME_PIXEL_COUNT * sizeof(uint16_t));
    memset(frame_buffers[1], 0, FRAME_PIXEL_COUNT * sizeof(uint16_t));
    esp_lcd_rgb_panel_event_callbacks_t callbacks = {};
    callbacks.on_vsync = on_frame_vsync;
    ESP_ERROR_CHECK(esp_lcd_rgb_panel_register_event_callbacks(
        lcd->getRefreshPanelHandle(), &callbacks, nullptr));
    visible_buffer = 0;
    photo_visible = false;
    sync_ok = true;
    Serial.println("Double-buffered display ready (soft photo transitions)");
}

bool waveshare_lcd_show(const uint16_t *pixels)
{
    if (!frame_lcd || !pixels || !frame_buffers[0] || !frame_buffers[1] || !sync_ok) return false;

    // Keep an unchanging copy of the old photo while alternating driver buffers.
    // If the extra allocation fails, a synchronized clean cut still works.
    uint16_t *previous = photo_visible ? static_cast<uint16_t *>(heap_caps_malloc(
        FRAME_PIXEL_COUNT * sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)) : nullptr;
    if (previous) memcpy(previous, frame_buffers[visible_buffer], FRAME_PIXEL_COUNT * sizeof(uint16_t));
    const int steps = previous ? FRAME_FADE_STEPS : 1;
    bool ok = true;
    for (int step = 1; step <= steps; ++step) {
        const int next = 1 - visible_buffer;
        if (step == steps) {
            memcpy(frame_buffers[next], pixels, FRAME_PIXEL_COUNT * sizeof(uint16_t));
        } else {
            frame_blend_rgb565(previous, pixels, frame_buffers[next], FRAME_PIXEL_COUNT,
                               static_cast<unsigned>(step * 256 / steps));
        }
        if (!present_buffer(next)) { ok = false; break; }
    }
    free(previous);
    if (ok) photo_visible = true;
    return ok;
}
