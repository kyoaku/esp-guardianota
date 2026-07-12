#include <Arduino.h>
#include <GuardianOTA.h>

GuardianOTA guardian;

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    GuardianConfig config;
    config.autoRollback = true;
    
    guardian.begin(config);
    
    // In ESP32, if the firmware was just updated via OTA,
    // the Rollback module (which is enabled by autoRollback = true)
    // will automatically mark the current firmware as valid in guardian.begin().
    // If it crashes before calling begin(), the ESP will rollback on next reboot.
    Serial.println("Rollback module initialized. App marked valid.");
}

void loop() {
    guardian.handle();
}
