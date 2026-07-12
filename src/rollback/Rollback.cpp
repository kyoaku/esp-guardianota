#include "Rollback.h"

#ifdef ESP32
#include <esp_ota_ops.h>
#endif

Rollback::Rollback(Logger* logger) : _logger(logger) {}

void Rollback::markValid() {
#ifdef ESP32
    const esp_partition_t* running = esp_ota_get_running_partition();
    esp_ota_img_states_t ota_state;
    
    if (esp_ota_get_state_partition(running, &ota_state) == ESP_OK) {
        if (ota_state == ESP_OTA_IMG_PENDING_VERIFY) {
            if (_logger) _logger->log(GUARDIAN_LOG_INFO, "Firmware pending verification. Marking as valid.");
            esp_err_t err = esp_ota_mark_app_valid_cancel_rollback();
            if (err == ESP_OK) {
                if (_logger) _logger->log(GUARDIAN_LOG_INFO, "Firmware marked as valid successfully.");
            } else {
                if (_logger) _logger->log(GUARDIAN_LOG_ERROR, "Failed to mark firmware as valid!");
            }
        }
    }
#else
    if (_logger) _logger->log(GUARDIAN_LOG_WARNING, "Rollback is not natively supported on ESP8266 in this framework.");
#endif
}

bool Rollback::isPending() {
#ifdef ESP32
    const esp_partition_t* running = esp_ota_get_running_partition();
    esp_ota_img_states_t ota_state;
    
    if (esp_ota_get_state_partition(running, &ota_state) == ESP_OK) {
        return (ota_state == ESP_OTA_IMG_PENDING_VERIFY);
    }
#endif
    return false;
}
