#pragma once

#include <Arduino.h>

enum GuardianLogLevel {
    GUARDIAN_LOG_DEBUG = 0,
    GUARDIAN_LOG_INFO,
    GUARDIAN_LOG_WARNING,
    GUARDIAN_LOG_ERROR
};

class Logger {
public:
    virtual ~Logger() = default;
    virtual void log(GuardianLogLevel level, const char* message) = 0;
};

class SerialLogger : public Logger {
public:
    void log(GuardianLogLevel level, const char* message) override;
};
