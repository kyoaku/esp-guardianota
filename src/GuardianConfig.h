#pragma once

#include <Arduino.h>
#include <string>

// Default configuration definitions
#define GUARDIAN_DEFAULT_CHECK_INTERVAL 3600
#define GUARDIAN_DEFAULT_AUTO_ROLLBACK true
#define GUARDIAN_DEFAULT_NEOPIXEL_PIN 48
#define GUARDIAN_DEFAULT_NEOPIXEL_COUNT 1
#define GUARDIAN_DEFAULT_IS_RGB true

struct GuardianConfig {
    std::string updateUrl;
    uint32_t checkInterval = GUARDIAN_DEFAULT_CHECK_INTERVAL;
    bool autoRollback = GUARDIAN_DEFAULT_AUTO_ROLLBACK;

    // LED / NeoPixel Configuration
    bool useStatusLed = true;
    int ledPin = GUARDIAN_DEFAULT_NEOPIXEL_PIN;
    bool isRgb = GUARDIAN_DEFAULT_IS_RGB;
    uint8_t brightness = 50;
    uint16_t flashDuration = 50;
};
