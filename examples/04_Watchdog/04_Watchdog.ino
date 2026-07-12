#include <Arduino.h>
#include <GuardianOTA.h>

GuardianOTA guardian;
unsigned long startTime;

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    // Initialize guardian which automatically starts the watchdog (default 15 seconds)
    guardian.begin();
    
    startTime = millis();
    Serial.println("Watchdog initialized. System will freeze in 20 seconds...");
}

void loop() {
    guardian.handle();
    
    // Manually feeding the watchdog in the main loop
    guardian.feed();
    
    // Simulate a crash/freeze after 20 seconds
    if (millis() - startTime > 20000) {
        Serial.println("Simulating freeze... Watchdog should reset the ESP32 soon.");
        while(true) {
            // Stuck in loop, watchdog is not fed!
        }
    }
}
