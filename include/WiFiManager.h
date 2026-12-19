#pragma once
#include "ConfigurationManager.h"
#include "NetworkHelp.h"
class WiFiManager {
    char activeSsid[33]{};
    uint32_t since=0;
    bool waiting=false,station=false,ap=false;
    void fallback(const cfg::ConfigurationManager& cfg);
public:
    char ip[16]{};
    const char* mode() const { return station?"STA":ap?"AP":waiting?"STA...":"Offline"; }
    int signal() const;
    void start(const cfg::ConfigurationManager& cfg);
    bool poll(const cfg::ConfigurationManager& cfg);
    bool draw(FontManager& font,uint16_t* frame) const;
};
