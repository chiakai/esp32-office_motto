#pragma once
#include "WiFiManager.h"
#include <esp_http_server.h>
#include <Preferences.h>

class WebServerManager {
    QueueHandle_t jobs=nullptr;
    SemaphoreHandle_t done=nullptr;
    httpd_handle_t server=nullptr;
    Preferences auth;
    char cookie[48]{},csrf[33]{};
    uint32_t active=0,lockedAt=0,lastPreview=0;
    unsigned failures=0;
    uint16_t* image=nullptr;
    char *body=nullptr,*out=nullptr;
    int status=0;
    bool download=false,login=false,binary=false;
    uint32_t actionAt=0;
    enum Action { None, Restart, Reconnect } action=None;
    static esp_err_t serve(httpd_req_t*);
    esp_err_t handle(httpd_req_t*);
    bool setPassword(const char*);
    bool verify(const char*);
    int route(httpd_req_t*,cfg::ConfigurationManager&,WiFiManager&,Controls&,bool&);
public:
    bool begin();
    bool tick(cfg::ConfigurationManager&,WiFiManager&,Controls&,bool& redraw);
};
