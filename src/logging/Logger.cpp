#include "Logger.h"

void SerialLogger::log(GuardianLogLevel level, const char* message) {
    const char* prefix = "";
    switch (level) {
        case GUARDIAN_LOG_DEBUG:   prefix = "[DEBUG] "; break;
        case GUARDIAN_LOG_INFO:    prefix = "[INFO] "; break;
        case GUARDIAN_LOG_WARNING: prefix = "[WARN] "; break;
        case GUARDIAN_LOG_ERROR:   prefix = "[ERROR] "; break;
    }
    
    Serial.print(prefix);
    Serial.println(message);
}
