#pragma once

#include "GuardianConfig.h"
#include "logging/Logger.h"
#include "watchdog/Watchdog.h"
#include "rollback/Rollback.h"
#include "ota/OTAProvider.h"
#include "ota/HttpServerOtaProvider.h"

#include <Adafruit_NeoPixel.h>

class GuardianOTA {
public:
    GuardianOTA();
    ~GuardianOTA();

    // Initialize GuardianOTA with optional configuration
    void begin(const GuardianConfig& config = GuardianConfig());

    // Non-blocking handle to be placed in the main loop
    void handle();

    // Manually feed the watchdog
    void feed();

    // Access to internal logger
    Logger* getLogger();

    // Dynamically enable/disable features (can be called before or after begin)
    void enableOTA(bool enable, uint16_t port = 80);
    void enableWatchdog(bool enable, uint32_t timeoutSeconds = 10);
    void enableRollback(bool enable);

private:
    GuardianConfig _config;
    SerialLogger _defaultLogger;
    Logger* _logger;
    
    Watchdog* _watchdog;
    Rollback* _rollback;
    OTAProvider* _otaProvider;
    
    // Status LED management
    Adafruit_NeoPixel* _pixel;
    unsigned long _lastBlinkTime;
    
    void _initStatusLed();
    void _setPixelColor(uint32_t color);
    void _blinkStatus(uint32_t color, unsigned long interval);
};
