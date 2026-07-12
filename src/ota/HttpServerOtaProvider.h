#pragma once

#include "OTAProvider.h"
#include <WebServer.h>
#include <Update.h>
#include "../logging/Logger.h"

class HttpServerOtaProvider : public OTAProvider {
public:
    HttpServerOtaProvider(Logger* logger, uint16_t port = 80);
    ~HttpServerOtaProvider();

    void begin() override;
    void handle() override;

private:
    WebServer _server;
    Logger* _logger;
    uint16_t _port;

    void _handleRoot();
    void _handleNotFound();
    void _otaHandleUpload();
    void _otaFinalize();
};
