/* This software is licensed under the MIT License: https://github.com/spacehuhntech/esp8266_deauther */

#pragma once

#include <cstdint>

enum LED_MODE {
    OFF,
    SCAN,
    ATTACK,
    IDLE
};

namespace led {
    void setup();
    void update(bool force = false);
    void setMode(LED_MODE new_mode, bool force = false);
    void setColor(uint8_t r, uint8_t g, uint8_t b);
    void setCustomColor(uint8_t r, uint8_t g, uint8_t b);
    void clearCustomColor();
    void setAlertColor(uint8_t r, uint8_t g, uint8_t b, bool on);
    void endAlert();
}
