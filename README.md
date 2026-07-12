# GuardianOTA

GuardianOTA is a modular, non-blocking PlatformIO library for ESP32 and ESP8266 designed to provide a robust OTA update mechanism, hardware and software watchdog capabilities, and firmware rollback features.

## Features

- **Modular Architecture**: Only use the features you need (OTA, Watchdog, Rollback).
- **Non-blocking**: Designed to be integrated directly into your `loop()` without using `delay()` or blocking loops.
- **Network Agnostic**: Does not manage WiFi or Ethernet connections directly. Bring your own network stack (WiFi, Ethernet, LTE, etc.).
- **ESP32 First**: Takes advantage of `esp_task_wdt` and ESP-IDF OTA rollback features. Secondary support for ESP8266.
- **Integrated Logging**: Modular logging system to route library logs to Serial or your own backend.

## Installation

Add `GuardianOTA` to your `platformio.ini`:

```ini
lib_deps =
    GuardianOTA
```

*(Note: Currently, you can point directly to this repository or copy it into your `lib/` folder).*

## Usage

### Minimal Example

```cpp
#include <Arduino.h>
#include <GuardianOTA.h>

GuardianOTA guardian;

void setup() {
    Serial.begin(115200);
    guardian.begin(); // Initializes with default settings (Watchdog + OTA server on port 80)
}

void loop() {
    guardian.handle(); // Non-blocking handle
}
```

### Advanced Configuration

```cpp
#include <Arduino.h>
#include <WiFi.h>
#include <GuardianOTA.h>

GuardianOTA guardian;

void setup() {
    Serial.begin(115200);
    
    // Connect to your network
    WiFi.begin("SSID", "PASSWORD");
    while (WiFi.status() != WL_CONNECTED) { delay(100); }
    
    GuardianConfig config;
    config.autoRollback = true;
    config.useStatusLed = true;
    config.ledPin = 48; // Built-in NeoPixel on some boards
    
    // Initialize GuardianOTA
    guardian.begin(config);
}

void loop() {
    guardian.handle();
    guardian.feed(); // Feed the watchdog manually if needed
}
```

## Modules

### HTTP Server OTA
GuardianOTA hosts an HTTP Server for OTA uploads (port 80 by default). Once the network is connected, navigate to the ESP's IP address to upload a new `.bin` firmware file. It verifies the Magic Byte (0xE9) before flashing.

### Watchdog
For ESP32, it automatically configures the `esp_task_wdt` hardware watchdog to prevent system freezes. For ESP8266, it uses the built-in software watchdog. Use `guardian.feed()` in your `loop()` to reset the timer.

### Rollback (ESP32 Only)
If `autoRollback` is enabled, GuardianOTA will mark the firmware as valid upon a successful boot. If the new OTA firmware crashes before `guardian.begin()` can be called, the ESP32 will automatically roll back to the previous partition on the next boot.

## Limitations on ESP8266
- Hardware Watchdog acts differently and uses `ESP.wdtEnable()`.
- Rollback functionality is not natively supported in the same way as ESP-IDF, so the Rollback module simply logs a warning.

## License
MIT
