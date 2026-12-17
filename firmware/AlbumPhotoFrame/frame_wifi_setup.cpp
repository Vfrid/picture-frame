#include "frame_wifi_setup.h"
#include <esp_system.h>

static WiFiManager manager;
static Preferences settings;
static String setup_name, setup_password;
static FrameWifiScreen setup_screen = nullptr;
static uint32_t disconnected_since = 0;
static bool was_connected = false;
static bool portal_was_shown = false;
static bool manual_setup = false;
static uint32_t last_saved_retry = 0;

static void remember_connected_network()
{
    // Keep a verified backup so a mistyped portal submission cannot replace it.
    const String ssid = WiFi.SSID();
    const String password = WiFi.psk();
    if (!ssid.length()) return;
    if (settings.getString("ssid", "") != ssid) settings.putString("ssid", ssid);
    if (settings.getString("pass", "") != password) settings.putString("pass", password);
}

static void start_setup_portal()
{
    if (!manager.getConfigPortalActive()) {
        manager.startConfigPortal(setup_name.c_str(), setup_password.c_str());
    }
}

void frame_wifi_begin(const char *legacy_ssid, const char *legacy_password, FrameWifiScreen screen)
{
    setup_screen = screen;
    settings.begin("frame-network", false);
    // GPIO0/BOOT is shared with an RGB data pin on this board. Use RESET instead.
    const bool force_setup = settings.getBool("quickboot", false);
    manual_setup = force_setup;
    settings.putBool("quickboot", !force_setup);
    if (!force_setup) delay(FRAME_WIFI_DOUBLE_RESET_MS);
    settings.putBool("quickboot", false);

    setup_password = settings.getString("setup-pass", "");
    if (setup_password.length() != 16) {
        static const char alphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
        setup_password = "";
        for (int i = 0; i < 16; ++i) setup_password += alphabet[esp_random() % (sizeof(alphabet) - 1)];
        settings.putString("setup-pass", setup_password);
    }
    char suffix[5];
    snprintf(suffix, sizeof(suffix), "%04X", static_cast<unsigned>(ESP.getEfuseMac() & 0xffff));
    setup_name = String("FRAMESETUP-") + suffix;

    manager.setDebugOutput(false); // Never log network or setup passwords.
    manager.setConnectTimeout(20);
    manager.setSaveConnectTimeout(20);
    manager.setConfigPortalBlocking(false);
    manager.setAPCallback([](WiFiManager *) {
        portal_was_shown = true;
        last_saved_retry = millis();
        if (setup_screen) setup_screen(setup_name.c_str(), setup_password.c_str());
        Serial.println("Wi-Fi setup is open. Follow the instructions on the frame.");
    });

    String saved_ssid = settings.getString("ssid", "");
    String saved_password = settings.getString("pass", "");
    // Existing config.h is a migration fallback; a verified saved network wins.
    if (!saved_ssid.length() && legacy_ssid && strlen(legacy_ssid) &&
        strcmp(legacy_ssid, "YOUR_WIFI_NAME") != 0) {
        saved_ssid = legacy_ssid;
        saved_password = legacy_password ? legacy_password : "";
    }
    if (saved_ssid.length()) manager.preloadWiFi(saved_ssid, saved_password);
    WiFi.setAutoReconnect(true);
    if (force_setup) {
        Serial.println("Double RESET detected. Opening Wi-Fi setup.");
        start_setup_portal();
    } else {
        Serial.println("Connecting to saved Wi-Fi (up to 20 seconds)...");
        manager.autoConnect(setup_name.c_str(), setup_password.c_str());
    }
    if (WiFi.status() == WL_CONNECTED && !manager.getConfigPortalActive()) {
        remember_connected_network();
        was_connected = true;
    } else {
        disconnected_since = millis();
    }
}

void frame_wifi_process()
{
    if (manager.getConfigPortalActive()) manager.process();
    const bool connected = WiFi.status() == WL_CONNECTED;
    // Recover from a router outage without interrupting a phone using the portal.
    // A manually requested setup stays open until the user chooses a network.
    if (!connected && manager.getConfigPortalActive() && !manual_setup &&
        WiFi.softAPgetStationNum() == 0 && millis() - last_saved_retry >= 30000) {
        last_saved_retry = millis();
        const String ssid = settings.getString("ssid", "");
        const String password = settings.getString("pass", "");
        if (ssid.length()) {
            WiFi.persistent(false);
            WiFi.mode(WIFI_AP_STA);
            WiFi.begin(ssid.c_str(), password.c_str());
        }
    }
    if (connected) {
        if (!was_connected || portal_was_shown) remember_connected_network();
        was_connected = true;
        if (portal_was_shown) {
            // Credentials and Wi-Fi flash operations finish before a fresh LCD
            // initialization. Also gives the phone time to receive its response.
            Serial.println("Wi-Fi saved. Restarting into the photo frame...");
            delay(1000);
            ESP.restart();
        }
        return;
    }
    if (was_connected) {
        was_connected = false;
        disconnected_since = millis();
    }
    if (frame_wifi_open_after_outage(millis(), disconnected_since, connected,
                                    manager.getConfigPortalActive())) {
        start_setup_portal();
    }
}

bool frame_wifi_portal_active()
{
    return manager.getConfigPortalActive();
}
