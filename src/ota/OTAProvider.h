#pragma once

class OTAProvider {
public:
    virtual ~OTAProvider() = default;
    
    // Initialize the OTA provider
    virtual void begin() = 0;
    
    // Non-blocking handle function, to be called in the main loop
    virtual void handle() = 0;
};
