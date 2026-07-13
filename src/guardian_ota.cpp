/**
 * @file guardian_ota.cpp
 * @author Kyoaku
 */

#include "guardian_ota.h"
#include <Arduino.h>

GuardianOTA::GuardianOTA(int ledPin, bool isRgb, uint8_t brightness, uint16_t flashDuration) 
    : _server(80), 
      _pixel(NEOPIXEL_COUNT, ledPin, NEO_GRB + NEO_KHZ800), 
      _ledPin(ledPin),
      _brightness(brightness),
      _flashDuration(flashDuration),
      _isRgb(isRgb),
      _isApMode(false), 
      _isStaConnected(false),
      _lastBlinkTime(0), 
      _ledState(false) {
}

void GuardianOTA::setWiFiCredentials(const String& ssid, const String& password) {
    Preferences prefs;
    prefs.begin(WIFI_NAMESPACE, false);
    prefs.putString("ssid", ssid);
    prefs.putString("password", password);
    prefs.end();
}

bool GuardianOTA::setAccessPointCredentials(const String& ssid, const String& password) {
    if (ssid.isEmpty() || (!password.isEmpty() && password.length() < 8)) {
        return false;
    }

    _apSsid = ssid;
    _apPassword = password;
    return true;
}

void GuardianOTA::begin() {
    Serial.begin(115200);
    delay(2000); 
    Serial.println("\n\n[SYSTEM] --- GuardianOTA Booting ---");
    
    if (_isRgb) {
        _pixel.begin();
        _pixel.setBrightness(_brightness); 
        _pixel.show();
    } else {
        pinMode(_ledPin, OUTPUT);
        digitalWrite(_ledPin, LOW);
    }
    Serial.flush();

    if (!_wifiConnect()) {
        _wifiStartAp();
    }

    _server.on("/", std::bind(&GuardianOTA::_handleRoot, this));
    _server.onNotFound(std::bind(&GuardianOTA::_handleNotFound, this));
    
    _server.on("/update", HTTP_POST,
               std::bind(&GuardianOTA::_otaFinalize, this),
               std::bind(&GuardianOTA::_otaHandleUpload, this));
    _server.begin();
    Serial.println("[SYSTEM] OTA Server Ready (Captive Portal active).");
    Serial.flush();
}

void GuardianOTA::loop() {
    _server.handleClient();
    
    if (_isApMode) {
        _dnsServer.processNextRequest();
        if (WiFi.softAPgetStationNum() > 0) {
            _setPixelColor(_pixel.Color(0, 255, 0)); 
        } else {
            _blink(_pixel.Color(0, 0, 255), 1000); 
        }
    } else if (_isStaConnected) {
        _setPixelColor(_pixel.Color(0, 255, 0)); 
    }
}

void GuardianOTA::_setPixelColor(uint32_t color) {
    if (_isRgb) {
        _pixel.setPixelColor(0, color);
        _pixel.show();
    } else {
        digitalWrite(_ledPin, color > 0 ? HIGH : LOW);
    }
}

void GuardianOTA::_blink(uint32_t color, unsigned long interval) {
    unsigned long now = millis();
    if (now - _lastBlinkTime >= interval) {
        _lastBlinkTime = now;
        _setPixelColor(color);
    } else if (now - _lastBlinkTime >= _flashDuration) {
        _setPixelColor(0);
    }
}

bool GuardianOTA::_wifiConnect() {
    Preferences prefs;
    prefs.begin(WIFI_NAMESPACE, true);
    if (!prefs.isKey("ssid")) {
        Serial.println("[WIFI] No SSID found.");
        prefs.end();
        return false;
    }
    String ssid = prefs.getString("ssid", "");
    String password = prefs.getString("password", "");
    prefs.end();

    Serial.printf("[WIFI] Connecting to: %s\n", ssid.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), password.c_str());

    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < STA_TIMEOUT_MS) {
        _blink(_pixel.Color(255, 150, 0), 400); 
        if (millis() % 1000 < 50) Serial.print(".");
        delay(50);
        yield();
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        _isStaConnected = true;
        _setPixelColor(_pixel.Color(0, 255, 0)); 
        Serial.print("[WIFI] Connected! IP: ");
        Serial.println(WiFi.localIP());
        return true;
    }
    return false;
}

void GuardianOTA::_wifiStartAp() {
    if (_apSsid.isEmpty()) {
        Serial.println("[WIFI] AP configuration missing. Call setAccessPointCredentials() before begin().");
        return;
    }

    _isApMode = true;
    WiFi.mode(WIFI_AP);
    WiFi.softAP(_apSsid.c_str(), _apPassword.c_str());
    _dnsServer.start(53, "*", WiFi.softAPIP());
    Serial.println("[WIFI] AP Mode started.");
}

void GuardianOTA::_handleRoot() {
    String html = "<!DOCTYPE html><html><head>"
                  "<meta charset='UTF-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
                  "<title>ESP Guardian Recovery</title>"
                  "<style>"
                  "body{font-family:-apple-system,sans-serif;background:#0f172a;color:#f8fafc;display:flex;justify-content:center;align-items:center;height:100vh;margin:0}"
                  ".card{background:#1e293b;padding:2rem;border-radius:1rem;box-shadow:0 10px 25px -5px rgba(0,0,0,0.3);width:100%;max-width:400px;text-align:center;border:1px solid #334155}"
                  "h1{margin-top:0;color:#38bdf8;font-size:1.5rem}p{color:#94a3b8;font-size:0.9rem}"
                  ".upload-btn-wrapper{position:relative;overflow:hidden;display:inline-block;width:100%}"
                  ".btn{border:2px solid #38bdf8;background:transparent;color:#38bdf8;padding:12px 20px;border-radius:8px;font-size:1rem;font-weight:bold;width:100%;cursor:pointer;display:block;box-sizing:border-box}"
                  ".btn:hover{background:#38bdf8;color:#0f172a}"
                  "input[type=file]{position:absolute;left:0;top:0;opacity:0;cursor:pointer;width:100%;height:100%}"
                  ".progress-container{margin-top:1.5rem;display:none}"
                  ".progress-bar{background:#334155;border-radius:10px;height:10px;overflow:hidden;margin:10px 0}"
                  ".progress-fill{background:#38bdf8;height:100%;width:0%;transition:width 0.3s}"
                  ".status{font-size:0.8rem;font-weight:bold;margin-top:10px}"
                  ".footer{margin-top:2rem;font-size:0.7rem;color:#475569}"
                  "</style></head><body>"
                  "<div class='card'>"
                  "<h1>🛡️ Guardian OTA</h1>"
                  "<p>Mode Recovery - Téléversez votre firmware principal (.bin)</p>"
                  "<div class='upload-btn-wrapper' id='uploadArea'>"
                  "<button class='btn'>Choisir un fichier</button>"
                  "<input type='file' name='update' id='fileInput' accept='.bin'>"
                  "</div>"
                  "<div class='progress-container' id='prg'>"
                  "<div class='progress-bar'><div class='progress-fill' id='pfill'></div></div>"
                  "<div class='status' id='stat'>Téléchargement : 0%</div>"
                  "</div>"
                  "<div class='footer'>ESP32 Resilience Framework by <a href='https://github.com/kyoaku/esp-guardianota' target='_blank' style='color:#38bdf8;text-decoration:none'>Kyoaku</a></div>"
                  "</div>"
                  "<script>"
                  "var input=document.getElementById('fileInput');"
                  "input.onchange=function(){"
                  "if(!input.files[0]) return;"
                  "if(!input.files[0].name.toLowerCase().endsWith('.bin')){"
                  "alert('Erreur : Seul un fichier .bin est accepté.');"
                  "input.value=''; return;"
                  "}"
                  "document.getElementById('uploadArea').style.display='none';"
                  "document.getElementById('prg').style.display='block';"
                  "var xhr=new XMLHttpRequest();"
                  "xhr.upload.addEventListener('progress',function(e){"
                  "if(e.lengthComputable){"
                  "var p=Math.round((e.loaded/e.total)*100);"
                  "document.getElementById('pfill').style.width=p+'%';"
                  "document.getElementById('stat').innerHTML='Téléchargement : '+p+'%';"
                  "if(p==100) document.getElementById('stat').innerHTML='Installation en cours...';"
                  "}"
                  "});"
                  "xhr.onload=function(){"
                  "if(xhr.status==200 && xhr.responseText.includes('OK')){"
                  "document.getElementById('stat').style.color='#4ade80';"
                  "document.getElementById('stat').innerHTML='Succès ! Redémarrage...';"
                  "setTimeout(function(){location.reload();},5000);"
                  "}else{"
                  "document.getElementById('stat').style.color='#f87171';"
                  "document.getElementById('stat').innerHTML='Erreur : Fichier invalide ou rejeté.';"
                  "setTimeout(function(){location.reload();},3000);"
                  "}"
                  "};"
                  "var fd=new FormData();"
                  "fd.append('update',input.files[0]);"
                  "xhr.open('POST','/update');"
                  "xhr.send(fd);"
                  "};"
                  "</script></body></html>";
    _server.send(200, "text/html", html);
}

void GuardianOTA::_handleNotFound() {
    _server.sendHeader("Location", "/", true);
    _server.send(302, "text/plain", "");
}

void GuardianOTA::_otaHandleUpload() {
    HTTPUpload& upload = _server.upload();
    if (upload.status == UPLOAD_FILE_START) {
        Serial.println("[OTA] Update Starting...");
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        // Sécurité Universelle : On vérifie que le premier octet est 0xE9 (Magic Byte Espressif)
        if (Update.progress() == 0 && upload.currentSize > 0) {
            if (upload.buf[0] != 0xE9) {
                Serial.println("[OTA] Error: Not a valid ESP firmware (Magic Byte 0xE9 missing)!");
                return; // On ignore la suite
            }
            if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
                 Serial.println("[OTA] Error: Update.begin failed!");
            }
        }
        if (!Update.hasError()) {
            Update.write(upload.buf, upload.currentSize);
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) {
            Serial.println("[OTA] Success!");
        } else {
            Serial.println("[OTA] Error: Update.end failed!");
        }
    }
}

void GuardianOTA::_otaFinalize() {
    _server.sendHeader("Connection", "close");
    _server.send(200, "text/plain", Update.hasError() ? "FAIL" : "OK");
    delay(1000);
    if (!Update.hasError()) ESP.restart();
}
