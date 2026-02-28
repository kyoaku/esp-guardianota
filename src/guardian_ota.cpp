/**
 * @file guardian_ota.cpp
 * @author Kyoaku
 * @brief ESP32 - GUARDIAN_OTA: Resilient OTA update system.
 * 
 * Copyright (c) 2026 Kyoaku
 * 
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#include "guardian_ota.h"
#include <Arduino.h>

GuardianOTA::GuardianOTA() : _server(80) {
    // Constructor initializes the WebServer instance
}

void GuardianOTA::begin() {
    Serial.begin(115200); // Initialize Serial communication

    _wifiInitDefaultsIfNeeded(); // Initialize default WiFi credentials if needed

    if (!_wifiConnect()) { // Try connecting to configured WiFi
        _wifiStartAp();    // If connection fails, start Access Point
    }

    _server.on("/", std::bind(&OtaResilience::_handleRoot, this));
    _server.on("/update", HTTP_POST,
               std::bind(&OtaResilience::_otaFinalize, this),
               std::bind(&OtaResilience::_otaHandleUpload, this));
    _server.begin();

    Serial.println("Web server started. Ready for OTA updates.");
}

void GuardianOTA::loop() {
    _server.handleClient();
}

// Private methods implementation below

// WiFi Management
bool GuardianOTA::_wifiConnect() {
    Preferences prefs;
    prefs.begin(WIFI_NAMESPACE, true); // read-only

    if (!prefs.isKey("ssid")) {
        prefs.end();
        return false;
    }

    String ssid = prefs.getString("ssid", "");
    String password = prefs.getString("password", "");
    prefs.end();

    if (ssid.length() == 0)
        return false;

    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), password.c_str());

    unsigned long startAttempt = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - startAttempt < STA_TIMEOUT_MS) {
        delay(250);
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("STA Connected");
        Serial.println(WiFi.localIP());
        return true;
    }

    Serial.println("STA Failed");
    return false;
}

void GuardianOTA::_wifiStartAp() {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);

    Serial.println("AP Started");
    Serial.println(WiFi.softAPIP());
}

void GuardianOTA::_wifiInitDefaultsIfNeeded() {
    Preferences prefs;
    prefs.begin(WIFI_NAMESPACE, false); // read/write

    if (!prefs.isKey("ssid")) {
        prefs.putString("ssid", DEFAULT_WIFI_SSID);
        prefs.putString("password", DEFAULT_WIFI_PASSWORD);

        Serial.println("Default WiFi credentials written to NVS");
    }

    prefs.end();
}

// Web Server Handlers
void GuardianOTA::_handleRoot() {
    _server.send(200, "text/html",
                 "<h1>ESP Recovery</h1>"
                 "<form method='POST' action='/update' enctype='multipart/form-data'>"
                 "<input type='file' name='update'>"
                 "<input type='submit' value='Update'>"
                 "</form>");
}

// OTA Management (integrated with Web Server)
void GuardianOTA::_otaHandleUpload() {
    HTTPUpload& upload = _server.upload();

    if (upload.status == UPLOAD_FILE_START) {
        Serial.println("OTA Update Start");
        Update.begin(UPDATE_SIZE_UNKNOWN);
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        Update.write(upload.buf, upload.currentSize);
    } else if (upload.status == UPLOAD_FILE_END) {
        Update.end(true);
        Serial.println("OTA Update End");
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        Update.end(false);
        Serial.println("OTA Update Aborted");
    }
}

void GuardianOTA::_otaFinalize() {
    _server.sendHeader("Connection", "close");
    _server.send(200, "text/plain",
                Update.hasError() ? "FAIL" : "OK");
    delay(1000);
    ESP.restart();
}
