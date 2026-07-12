#include "GuardianOTA.h"

GuardianOTA::GuardianOTA() 
    : _logger(&_defaultLogger), 
      _watchdog(nullptr), 
      _rollback(nullptr), 
      _otaProvider(nullptr), 
      _pixel(nullptr),
      _lastBlinkTime(0) {
}

GuardianOTA::~GuardianOTA() {
    if (_watchdog) delete _watchdog;
    if (_rollback) delete _rollback;
    if (_otaProvider) delete _otaProvider;
    if (_pixel) delete _pixel;
}

void GuardianOTA::begin(const GuardianConfig& config) {
    _config = config;

    _logger->log(GUARDIAN_LOG_INFO, "GuardianOTA Booting...");

    if (_config.useStatusLed) {
        _initStatusLed();
    }

    if (_config.autoRollback && !_rollback) {
        enableRollback(true);
    }

    // By default, enable Watchdog and OTA if not explicitly configured otherwise
    // But since the API says "API optionnelle: enableOTA(), enableWatchdog()",
    // we will check if they were enabled by the user before begin().
    // If they aren't instantiated, we can provide sensible defaults if we want,
    // but a modular library should probably wait for enableXXX calls or do it based on config.
    // The previous implementation had OTA enabled by default. Let's enable OTA and Watchdog if not already set.
    if (!_otaProvider) {
        enableOTA(true);
    }
    
    if (!_watchdog) {
        enableWatchdog(true, 15); // 15 seconds default timeout
    }

    // Call begin on modules
    if (_rollback) {
        _rollback->markValid();
    }
    
    if (_otaProvider) {
        _otaProvider->begin();
    }

    if (_watchdog) {
        _watchdog->begin();
    }

    _logger->log(GUARDIAN_LOG_INFO, "GuardianOTA Initialization Complete.");
}

void GuardianOTA::handle() {
    if (_otaProvider) {
        _otaProvider->handle();
    }

    // Default status LED blinking: blue pulse to indicate alive
    if (_config.useStatusLed) {
        _blinkStatus(0x0000FF, 2000); // Blue blink every 2 seconds
    }
}

void GuardianOTA::feed() {
    if (_watchdog) {
        _watchdog->feed();
    }
}

Logger* GuardianOTA::getLogger() {
    return _logger;
}

void GuardianOTA::enableOTA(bool enable, uint16_t port) {
    if (enable) {
        if (!_otaProvider) {
            _otaProvider = new HttpServerOtaProvider(_logger, port);
        }
    } else {
        if (_otaProvider) {
            delete _otaProvider;
            _otaProvider = nullptr;
        }
    }
}

void GuardianOTA::enableWatchdog(bool enable, uint32_t timeoutSeconds) {
    if (enable) {
        if (!_watchdog) {
            _watchdog = new Watchdog(_logger, timeoutSeconds);
        }
    } else {
        if (_watchdog) {
            delete _watchdog;
            _watchdog = nullptr;
        }
    }
}

void GuardianOTA::enableRollback(bool enable) {
    if (enable) {
        if (!_rollback) {
            _rollback = new Rollback(_logger);
        }
    } else {
        if (_rollback) {
            delete _rollback;
            _rollback = nullptr;
        }
    }
}

void GuardianOTA::_initStatusLed() {
    if (_config.isRgb) {
        _pixel = new Adafruit_NeoPixel(1, _config.ledPin, NEO_GRB + NEO_KHZ800);
        _pixel->begin();
        _pixel->setBrightness(_config.brightness);
        _pixel->show();
    } else {
        pinMode(_config.ledPin, OUTPUT);
        digitalWrite(_config.ledPin, LOW);
    }
}

void GuardianOTA::_setPixelColor(uint32_t color) {
    if (!_config.useStatusLed) return;
    
    if (_config.isRgb && _pixel) {
        _pixel->setPixelColor(0, color);
        _pixel->show();
    } else {
        // Simple logic: if color > 0, turn LED on, else off
        digitalWrite(_config.ledPin, color > 0 ? HIGH : LOW);
    }
}

void GuardianOTA::_blinkStatus(uint32_t color, unsigned long interval) {
    unsigned long now = millis();
    if (now - _lastBlinkTime >= interval) {
        _lastBlinkTime = now;
        _setPixelColor(color);
    } else if (now - _lastBlinkTime >= _config.flashDuration) {
        _setPixelColor(0);
    }
}
