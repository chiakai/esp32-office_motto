#include "WiFiManager.h"
#include <WiFi.h>
#include <esp_wifi.h>
#include <qrcode.h>
namespace {
uint16_t* target=nullptr; // Synchronous callback on the sole rendering task.
void modules(esp_qrcode_handle_t code) {
    int n=esp_qrcode_get_size(code);
    int scale=140/(n+8);
    int left=72-n*scale/2,top=85-n*scale/2;
    for(int y=0;y<n;++y) for(int x=0;x<n;++x)
        if(esp_qrcode_get_module(code,x,y))
            for(int i=0;i<scale;++i) for(int j=0;j<scale;++j)
                target[(top+y*scale+i)*app::width+left+x*scale+j]=0;
}
}
int WiFiManager::signal() const { return station?WiFi.RSSI():0; }
void WiFiManager::fallback(const cfg::ConfigurationManager& cfg) {
    station=waiting=false;
    since=millis();
    strcpy(activeSsid,cfg.snapshot()["network"]["ap"]["ssid"].as<const char*>());
    ap=WiFi.mode(WIFI_AP) && WiFi.softAP(activeSsid);
    wifi_config_t actual{};
    ap=ap && esp_wifi_get_config(WIFI_IF_AP,&actual)==ESP_OK && actual.ap.authmode==WIFI_AUTH_OPEN;
    if(!ap) Serial.println("ERROR: open AP");
}
void WiFiManager::start(const cfg::ConfigurationManager& cfg) {
    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);
    WiFi.mode(WIFI_OFF);
    station=ap=waiting=false;
    ip[0]=0;
    auto net=cfg.snapshot()["network"];
    if(net["mode"]=="STA" && WiFi.mode(WIFI_STA)) {
        since=millis();
        waiting=true;
        WiFi.begin(net["sta"]["ssid"].as<const char*>(),cfg.wifiCredentials().sta);
    } else fallback(cfg);
    poll(cfg);
}
bool WiFiManager::poll(const cfg::ConfigurationManager& cfg) {
    auto prior=mode();
    if(waiting || station) {
        if(WiFi.status()==WL_CONNECTED && uint32_t(WiFi.localIP())) {
            station=true;
            waiting=false;
        } else if(station || millis()-since>=30000) fallback(cfg);
    } else if(!ap && millis()-since>=5000) fallback(cfg);
    IPAddress address=station?WiFi.localIP():ap?WiFi.softAPIP():IPAddress(uint32_t(0));
    char next[16]{};
    if(uint32_t(address)) snprintf(next,sizeof next,"%u.%u.%u.%u",address[0],address[1],address[2],address[3]);
    bool changed=strcmp(ip,next) || strcmp(prior,mode());
    strcpy(ip,next);
    return changed;
}
bool WiFiManager::draw(FontManager& font,uint16_t* frame) const {
    if(!networkHelp::render(font,frame,mode(),ip)) return false;
    char address[96];
    if(!networkHelp::payload(address,ip,ap?activeSsid:nullptr)) return true;
    auto options=ESP_QRCODE_CONFIG_DEFAULT();
    options.display_func=modules;
    options.max_qrcode_version=5;
    options.qrcode_ecc_level=ESP_QRCODE_ECC_MED;
    target=frame;
    bool ok=esp_qrcode_generate(&options,address)==ESP_OK;
    target=nullptr;
    return ok;
}
