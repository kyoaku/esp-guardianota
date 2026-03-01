/**
 * @file guardian_ota.h
 * @author Kyoaku
 */

#pragma once
#include <WebServer.h>
#include <WiFi.h>
#include <Update.h>
#include <Preferences.h>
#include <Adafruit_NeoPixel.h>
#include <DNSServer.h>
#include "config.h"

class GuardianOTA {
public:
    // Ajout de flashDuration (par défaut 50ms)
    GuardianOTA(int ledPin = NEOPIXEL_PIN, bool isRgb = true, uint8_t brightness = 50, uint16_t flashDuration = 50);
    void begin();
    void loop();

private:
    WebServer _server;
    DNSServer _dnsServer;
    Adafruit_NeoPixel _pixel;
    int _ledPin;
    uint8_t _brightness;
    uint16_t _flashDuration;
    bool _isRgb;
    bool _isApMode;
    bool _isStaConnected;
    unsigned long _lastBlinkTime;
    bool _ledState;

    // WiFi Management
    bool _wifiConnect();
    void _wifiStartAp();
    void _wifiInitDefaultsIfNeeded();

    // LED Management
    void _setPixelColor(uint32_t color);
    void _blink(uint32_t color, unsigned long interval = 500);

    // Web Server Handlers
    void _handleRoot();
    void _handleNotFound();
    void _handleUpdate();

    // OTA Management
    void _otaHandleUpload();
    void _otaFinalize();
};
