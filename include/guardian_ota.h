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

    /** Saves Wi-Fi credentials in NVS. Call before begin() to use station mode. */
    void setWiFiCredentials(const String& ssid, const String& password);

    /**
     * Configures the recovery access point. Call before begin().
     * An empty password creates an open access point; otherwise it must contain
     * at least eight characters. Returns false when the configuration is invalid.
     */
    bool setAccessPointCredentials(const String& ssid, const String& password);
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
    String _apSsid;
    String _apPassword;
    unsigned long _lastBlinkTime;
    bool _ledState;

    // WiFi Management
    bool _wifiConnect();
    void _wifiStartAp();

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
