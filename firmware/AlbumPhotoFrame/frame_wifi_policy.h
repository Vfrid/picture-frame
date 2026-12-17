#pragma once
#include <stdint.h>
// Pure timing policy shared by the firmware and host tests.
static const uint32_t FRAME_WIFI_OUTAGE_MS = 90000;
static const uint32_t FRAME_WIFI_DOUBLE_RESET_MS = 1500;
static inline bool frame_wifi_open_after_outage(uint32_t now, uint32_t since,
                                               bool connected, bool portal_open)
{
    return !connected && !portal_open && static_cast<uint32_t>(now - since) >= FRAME_WIFI_OUTAGE_MS;
}
