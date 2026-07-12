#include <Arduino.h>
#include <WiFi.h>
#include <GuardianOTA.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

GuardianOTA guardian;

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    // Connect to WiFi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi connected.");
    
    // The library won't manage WiFi, so we just pass configuration
    GuardianConfig config;
    config.useStatusLed = true;
    
    // Guardian will start the HTTP Server OTA provider on port 80 by default
    guardian.begin(config);
    
    Serial.print("OTA HTTP Server started. Upload firmware at http://");
    Serial.println(WiFi.localIP());
}

void loop() {
    guardian.handle();
}
