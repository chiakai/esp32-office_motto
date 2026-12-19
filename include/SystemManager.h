#pragma once
#include "Controls.h"
#include <Preferences.h>
#include "DisplayManager.h"
#include "FontManager.h"
#include "BacklightManager.h"
#include "TextLayoutEngine.h"
#include "ConfigurationManager.h"
#include "DeviceStorage.h"
#include <atomic>
#include "WebServerManager.h"
class SystemManager {
public:
    void init();
    void tick();
private:
    QueueHandle_t commands_=nullptr;
    static void worker(void* context);
    void initializeScreen();
    struct Request {
        uint16_t bits;
        uint32_t page;
        bool demo;
        uint8_t help;
        bool bars;
    };
    Controls controls_,remote_;
    QueueHandle_t changes_=nullptr;
    std::atomic<bool> pending_{false};
    WiFiManager wifi_;
    WebServerManager web_;
    void service();

    ButtonManager buttons_;
    bool bars_=false;
    Request snapshot() const;
    Request shown_{};
    void execute(Request request,bool force=false);
    DeviceStorage storage_;
    cfg::ConfigurationManager* config_=nullptr;
    std::atomic<bool> initialized_{false};
    bool demo_=false;
    PageManager bootPages_;
    bool restoreRequested_=false;
    bool loadConfig();
    uint16_t saved_=100;
    uint32_t lastRetry_=0;
    void save();
    QueueHandle_t updates_=nullptr;
    uint32_t rejected_=0;
    DisplayManager display_;
    FontManager font_;
    BacklightManager backlight_;
    TextLayoutEngine layout_{font_};
    bool ready_=false,splashPending_=false;
    uint32_t splashElapsed_=0;
    void beginWhite();
    void finishStartup();
    bool whitePending_=false;
    uint32_t whiteStart_=0,whiteElapsed_=0;
    const char* stage_="startup";
    unsigned psramBytes_=0;
    uint32_t firstFrameMs_=0;
    int64_t measureUs_=0, rasterUs_=0, lcdUs_=0;
    void report() const;
    uint32_t lastReport_=0;
};
