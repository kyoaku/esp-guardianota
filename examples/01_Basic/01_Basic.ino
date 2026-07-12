#include <Arduino.h>
#include <GuardianOTA.h>

GuardianOTA guardian;

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    // Begin with default configuration
    guardian.begin();
    
    Serial.println("System initialized. GuardianOTA is running.");
}

void loop() {
    // Non-blocking handle
    guardian.handle();
    
    // Simulate other main loop work
    delay(10);
}
