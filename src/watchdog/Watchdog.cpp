#include "Watchdog.h"

Watchdog::Watchdog(Logger* logger, uint32_t timeoutSeconds) 
    : _logger(logger), _timeoutSeconds(timeoutSeconds) {}

Watchdog::~Watchdog() {
#ifdef ESP32
    esp_task_wdt_delete(NULL);
    esp_task_wdt_deinit();
#endif
}

void Watchdog::begin() {
#ifdef ESP32
    // Initialize task WDT
    esp_task_wdt_config_t config = {
        .timeout_ms = _timeoutSeconds * 1000,
        .idle_core_mask = 0,
        .trigger_panic = true
    };
    esp_task_wdt_init(&config);
    esp_task_wdt_add(NULL);
#elif defined(ESP8266)
    ESP.wdtEnable(_timeoutSeconds * 1000);
#endif

    if (_logger) _logger->log(GUARDIAN_LOG_INFO, "Watchdog initialized.");
}

void Watchdog::feed() {
#ifdef ESP32
    esp_task_wdt_reset();
#elif defined(ESP8266)
    ESP.wdtFeed();
#endif
}
