#pragma once

#include <Arduino.h>
#include "../logging/Logger.h"

#ifdef ESP32
#include <esp_task_wdt.h>
#endif

class Watchdog {
public:
    Watchdog(Logger* logger, uint32_t timeoutSeconds = 10);
    ~Watchdog();

    void begin();
    void feed();

private:
    Logger* _logger;
    uint32_t _timeoutSeconds;
};
