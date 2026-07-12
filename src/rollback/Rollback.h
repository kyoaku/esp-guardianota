#pragma once

#include <Arduino.h>
#include "../logging/Logger.h"

class Rollback {
public:
    Rollback(Logger* logger);
    
    // Checks the state and marks app as valid if it's the first boot after OTA
    void markValid();
    
    // Check if we are currently running a pending rollback partition
    bool isPending();

private:
    Logger* _logger;
};
