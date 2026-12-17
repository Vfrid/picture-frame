#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <JPEGDEC.h>
#include <esp_heap_caps.h>
#include <time.h>
#include <atomic>
#include <freertos/semphr.h>
#include "config.h"
#include "github_ca.h"
#include "waveshare_lcd_port.h"
#include "frame_wifi_setup.h"
#include "frame_setup_screen.h"
#include "frame_touch.h"

static const int SCREEN_W = 800;
static const int SCREEN_H = 480;
static const size_t MAX_JPEG_BYTES = 1024 * 1024;
static uint16_t *canvas = nullptr;
static JPEGDEC jpeg;
static int photoX = 0, photoY = 0;
static String lastETag;
static unsigned long lastAttempt = 0;
static bool display_started = false;
static bool photo_checked = false;
static SemaphoreHandle_t frame_screen_mutex=nullptr;
static std::atomic<bool> frame_network_paused(false);
class FrameScreenGuard {
public:
 bool ok;
 FrameScreenGuard():ok(frame_screen_mutex&&xSemaphoreTake(frame_screen_mutex,portMAX_DELAY)==pdTRUE){}
 ~FrameScreenGuard(){if(ok)xSemaphoreGive(frame_screen_mutex);}
};

bool ensureFrameDisplay()
{
    if (display_started) return canvas != nullptr;
    waveshare_lcd_init();
    display_started = true;
    canvas = static_cast<uint16_t *>(heap_caps_malloc(SCREEN_W * SCREEN_H * sizeof(uint16_t),
                                      MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!canvas) Serial.println("PSRAM allocation failed. Enable OPI PSRAM.");
    return canvas != nullptr;
}

void showWifiSetup(const char *network, const char *password)
{
    frame_network_paused=true;
    FrameScreenGuard guard;
    if (!guard.ok||!ensureFrameDisplay()) return;
    frame_draw_setup_screen(canvas, network, password);
    waveshare_lcd_show(canvas);
}

// HTTPClient writes decoded HTTP bodies here, including chunked responses.
class ImageStream : public Stream {
public:
    uint8_t *data;
    size_t capacity, used = 0;
    bool overflow = false;
    ImageStream(uint8_t *p, size_t n) : data(p), capacity(n) {}
    size_t write(uint8_t value) override { return write(&value, 1); }
    size_t write(const uint8_t *p, size_t n) override {
        if (n > capacity - used) { overflow = true; return 0; }
        memcpy(data + used, p, n);
        used += n;
        return n;
    }
    int available() override { return 0; }
    int read() override { return -1; }
    int peek() override { return -1; }
    void flush() override {}
};

int drawJPEGBlock(JPEGDRAW *block)
{
    int x = block->x + photoX, y = block->y + photoY;
    int width = block->iWidthUsed > 0 ? block->iWidthUsed : block->iWidth;
    if (x < 0 || y < 0 || x >= SCREEN_W || y >= SCREEN_H) return 0;
    if (width > SCREEN_W - x) width = SCREEN_W - x;
    int height = block->iHeight;
    if (height > SCREEN_H - y) height = SCREEN_H - y;
    for (int row = 0; row < height; ++row) {
        memcpy(canvas + (y + row) * SCREEN_W + x,
               block->pPixels + row * block->iWidth, width * sizeof(uint16_t));
    }
    return 1;
}

bool displayJPEG(uint8_t *data, size_t size)
{
    FrameScreenGuard guard;
    if(!guard.ok||frame_network_paused.load())return false;
    if (!jpeg.openRAM(data, static_cast<int>(size), drawJPEGBlock)) {
        Serial.printf("Cannot open JPEG; decoder error %d\n", jpeg.getLastError());
        return false;
    }
    int w = jpeg.getWidth(), h = jpeg.getHeight();
    if (jpeg.getJPEGType() != JPEG_MODE_BASELINE || w < 1 || h < 1 || w > SCREEN_W || h > SCREEN_H) {
        Serial.printf("Use a baseline JPG no larger than 800 x 480. Received %d x %d, type %d\n",
                      w, h, jpeg.getJPEGType());
        jpeg.close();
        return false;
    }
    photoX = (SCREEN_W - w) / 2;
    photoY = (SCREEN_H - h) / 2;
    memset(canvas, 0, SCREEN_W * SCREEN_H * sizeof(uint16_t));
    jpeg.setPixelType(RGB565_LITTLE_ENDIAN);
    bool decoded = jpeg.decode(0, 0, 0) != 0;
    if (!decoded) Serial.printf("JPEG decode failed: %d\n", jpeg.getLastError());
    jpeg.close();
    if (!decoded) return false;
    if (!waveshare_lcd_show(canvas)) {
        Serial.println("Screen draw failed");
        return false;
    }
    Serial.println("Downloaded photo displayed!");
    return true;
}

bool ensureClock()
{
    if (time(nullptr) >= 1700000000) return true;
    Serial.println("Setting clock for secure HTTPS...");
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    unsigned long start = millis();
    while (time(nullptr) < 1700000000 && millis() - start < 30000) delay(250);
    if (time(nullptr) < 1700000000) {
        Serial.println("Clock sync failed; will retry. Check the network permits NTP.");
        return false;
    }
    return true;
}

void fetchPhoto()
{
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("Waiting for saved Wi-Fi; setup opens automatically if needed.");
        WiFi.reconnect();
        return;
    }
    if (!ensureClock()) return;
    WiFiClientSecure secureClient;
    secureClient.setCACertBundle(GITHUB_CA_BUNDLE, sizeof(GITHUB_CA_BUNDLE));
    secureClient.setHandshakeTimeout(20);
    HTTPClient http;
    http.setConnectTimeout(15000);
    http.setTimeout(20000);
    if (!http.begin(secureClient, PHOTO_URL)) {
        Serial.println("Could not start HTTPS request");
        return;
    }
    const char *headers[] = {"ETag"};
    http.collectHeaders(headers, 1);
    http.addHeader("Authorization", String("Bearer ") + FRAME_TOKEN);
    if (lastETag.length()) http.addHeader("If-None-Match", lastETag);
    Serial.println("Checking album photo...");
    int status = http.GET();
    if (status == 304) {
        Serial.println("Photo unchanged");
        http.end();
        return;
    }
    if (status == 404 && !frame_network_paused.load()) {
        FrameScreenGuard guard;
        if(guard.ok&&canvas){
            for(size_t i=0;i<800u*480u;++i)canvas[i]=0xEF7D;
            frame_setup_text(canvas,35,170,"CHOOSE AN ALBUM ON THE WEBSITE",3,0x1947);
            waveshare_lcd_show(canvas);
        }
    }
    if (status != HTTP_CODE_OK) {
        Serial.printf("Photo request failed: HTTP %d\n", status);
        if (status < 0) Serial.println(HTTPClient::errorToString(status));
        http.end();
        return;
    }
    int expected = http.getSize();
    if (expected == 0 || expected > static_cast<int>(MAX_JPEG_BYTES)) {
        Serial.println("Image is empty or over the 1 MB test limit");
        http.end();
        return;
    }
    size_t capacity = expected > 0 ? static_cast<size_t>(expected) : MAX_JPEG_BYTES;
    uint8_t *bytes = static_cast<uint8_t *>(heap_caps_malloc(capacity, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!bytes) {
        Serial.println("Not enough PSRAM for download. Check Tools > PSRAM > OPI PSRAM.");
        http.end();
        return;
    }
    ImageStream sink(bytes, capacity);
    int received = http.writeToStream(&sink);
    String newETag = http.header("ETag");
    http.end();
    if (received <= 0 || sink.overflow || (expected > 0 && sink.used != static_cast<size_t>(expected))) {
        Serial.printf("Incomplete image download: %u bytes\n", static_cast<unsigned>(sink.used));
    } else if (displayJPEG(bytes, sink.used)) {
        lastETag = newETag;
    }
    free(bytes);
}

#include "frame_todo_runtime.h"

void setup()
{
    Serial.begin(115200);
    delay(200);
    Serial.println("Starting Picture Frame: photo albums and touchscreen to-do lists");
    frame_screen_mutex=xSemaphoreCreateMutex();
    if(!frame_screen_mutex){Serial.println("Screen mutex allocation failed");return;}
    frame_wifi_begin(WIFI_SSID,WIFI_PASSWORD,showWifiSetup);
    if(!ensureFrameDisplay())return;
    frame_touch_ready=frame_touch_begin();
    frame_states=xQueueCreate(1,sizeof(FrameTodoState *));
    frame_actions=xQueueCreate(1,sizeof(FrameAction));
    if(!frame_states||!frame_actions){Serial.println("Task queue allocation failed");return;}
    frame_network_paused=frame_wifi_portal_active();
    if(!frame_network_paused.load()){
        FrameScreenGuard guard;
        for(size_t i=0;i<800u*480u;++i)canvas[i]=0xEF7D;
        frame_setup_text(canvas,38,190,"CONNECTING TO YOUR FRAME...",3,0x1947);
        waveshare_lcd_show(canvas);
    }
    if(xTaskCreatePinnedToCore(frame_network_task,"frame-network",12288,nullptr,1,nullptr,0)!=pdPASS)
        Serial.println("Network task could not start. Press RESET.");
}

void loop()
{
    frame_wifi_process();
    frame_network_paused=frame_wifi_portal_active();
    if(frame_states&&frame_actions&&!frame_network_paused.load())frame_process_tasks();
    delay(20);
}
