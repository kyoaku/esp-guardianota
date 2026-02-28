/**
 * @file guardian_ota.h
 * @author Kyoaku
 * @brief ESP32 - GUARDIAN_OTA: Resilient OTA update system.
 * 
 * Copyright (c) 2026 Kyoaku
 * 
 * Licensed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#pragma once
#include <WebServer.h>
#include <WiFi.h> // For WiFi.mode, WiFi.begin, etc.
#include <Update.h> // For Update.begin, Update.write, Update.end
#include <Preferences.h> // For WiFi credentials management

// Define constants for WiFi and AP mode
#define WIFI_NAMESPACE "wifi_creds"
#define STA_TIMEOUT_MS 15000 // 15 seconds for STA connection
#define AP_SSID "ESP_RECOVERY_AP"
#define AP_PASSWORD "12345678" // Default AP password
#define DEFAULT_WIFI_SSID "YOUR_SSID" // Default STA SSID if not set
#define DEFAULT_WIFI_PASSWORD "YOUR_PASSWORD" // Default STA password if not set

class GuardianOTA {
public:
    GuardianOTA();
    void begin();
    void loop();

private:
    WebServer _server;

    // WiFi Management
    bool _wifiConnect();
    void _wifiStartAp();
    void _wifiInitDefaultsIfNeeded();

    // Web Server Handlers
    void _handleRoot();
    void _handleUpdate(); // For processing the POST request, uses OTA functions

    // OTA Management
    void _otaHandleUpload();
    void _otaFinalize();
};
