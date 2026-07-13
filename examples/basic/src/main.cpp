#include <Arduino.h>
#include <guardian_ota.h>

// The default constructor uses the LED settings declared in guardian_ota.h.
GuardianOTA guardian;

void setup() {
    guardian.setAccessPointCredentials("ESP_RECOVERY_AP", "12345678");
    guardian.begin();
}

void loop() {
    guardian.loop();
}
