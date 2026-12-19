#include "SystemManager.h"
#include "Version.h"
#include <LittleFS.h>
#include <esp_timer.h>
#include <soc/esp32s3/spiram.h>
#include <esp_system.h>
#include <WiFiClient.h>
namespace {
std::atomic<bool> testing{false};
void httpTest(void*) {
    // Exercise the actual HTTP listener without connecting a PC or reading credentials.
    for(bool write:{false,true}) {
        WiFiClient client;
        client.setTimeout(3);
        int code=0;
        if(client.connect(IPAddress(127,0,0,1),80,2000)) {
            client.printf("%s HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\nContent-Length: 0\r\n\r\n",
                          write?"PUT /api/display/rotation":"GET /");
            char line[64]{};
            client.readBytesUntil('\n',line,sizeof line-1);
            sscanf(line,"HTTP/1.1 %d",&code);
        }
        Serial.printf("HTTP %s %d\n",write?"unauthorized":"home",code);
        client.stop();
    }
    testing.store(false);
    vTaskDelete(nullptr);
}
}

namespace {
Page sample(char id) {
    Page page;
    if(id=='1') {
        page.count=1;
        page.lines[0]={"繁體简体 ABC 123，。",app::blue};
    } else if(id=='2') {
        page.count=2;
        page.lines[0]={"j(f) Ágy",app::blue};
        page.lines[1]={"辦公室 Office",app::red};
    } else {
        page.count=3;
        page.smallFirstLine=true;
        page.lines={Line{"DON'T ADVISE ME",app::blue},Line{"意見接受",app::blue},Line{"態度照舊",app::red}};
    }
    return page;
}
}
void SystemManager::report() const {
    Serial.printf("STATE page=%u help=%u rotation=%u brightness=%u slide=%u saved=%u\n",
        shown_.page,shown_.help,shown_.bits&256?180:0,shown_.bits&255,
        unsigned(bool(shown_.bits&512)),unsigned(saved_==shown_.bits));
    Serial.printf("POC worker_stack_min_free=%u reset=%d uptime_ms=%lu hits=%u evictions=%u\n",
        unsigned(uxTaskGetStackHighWaterMark(nullptr)),int(esp_reset_reason()),millis(),font_.hits(),font_.evictions());
    Serial.printf("POC %s stage=%s flash=%u psram_chip=%u psram_heap=%u GPIO14=%d GPIO0=%d heap=%u psram_free=%u\n",
        firmwareVersion,stage_,ESP.getFlashChipSize(),psramBytes_,ESP.getPsramSize(),
        digitalRead(hw::button1),digitalRead(hw::button2),ESP.getFreeHeap(),ESP.getFreePsram());
    if(ready_) Serial.printf("SPLASH first_ms=%lu held_ms=%lu white_ms=%lu motto_start_ms=%lu ap_open=%u\n",
        firstFrameMs_,splashElapsed_,whiteElapsed_,whiteStart_+whiteElapsed_,unsigned(!strcmp(wifi_.mode(),"AP")));
    if(ready_) Serial.printf("boot measure_us=%lld raster_us=%lld lcd_us=%lld first_frame_ms=%lu\n",
        measureUs_,rasterUs_,lcdUs_,firstFrameMs_);
}
void SystemManager::init() {
    Serial.begin(115200); // No waiting for USB host.
    pinMode(hw::button1,INPUT_PULLUP); pinMode(hw::button2,INPUT_PULLUP);
    buttons_.cancel(millis());
    updates_=xQueueCreate(1,sizeof(Request));
    changes_=xQueueCreate(1,sizeof(Controls));
    commands_=xQueueCreate(4,sizeof(char));
    if(!changes_ || !commands_ || !updates_ || xTaskCreatePinnedToCore(worker,"render",32768,this,1,nullptr,0)!=pdPASS) {
        if(updates_) vQueueDelete(updates_);
        if(commands_) vQueueDelete(commands_);
        commands_=nullptr;
        Serial.println("ERROR: render worker");
    }
}
void SystemManager::worker(void* context) {
    auto& owner=*static_cast<SystemManager*>(context);
    owner.initializeScreen();
    for(;;) {
        if(owner.splashPending_ && StartupScreen::elapsed(owner.firstFrameMs_,millis()))
            owner.beginWhite();
        if(owner.whitePending_ && StartupScreen::whiteElapsed(owner.whiteStart_,millis()))
            owner.finishStartup();
        Request next;
        if(!owner.pending_.load() && xQueueReceive(owner.updates_,&next,0)==pdTRUE && owner.ready_) owner.execute(next);
        char cmd;
        if(xQueueReceive(owner.commands_,&cmd,pdMS_TO_TICKS(10))==pdTRUE) {
            if(cmd=='?') {
                owner.report();
                Serial.printf("NET %s %s\n",owner.wifi_.mode(),owner.wifi_.ip);
            }
            else if(cmd=='w' && owner.ready_) {
                if(!testing.exchange(true) && xTaskCreate(httpTest,"web-test",6144,nullptr,1,nullptr)!=pdPASS)
                    testing.store(false);
            }
            else if(owner.ready_ && !owner.shown_.help) {
                auto start=esp_timer_get_time();
                auto page=sample(cmd);
                Layout l;
                if(owner.layout_.layout(page,l)!=Error::Ok ||
                   owner.layout_.render(page,l,owner.display_.frame(),app::framePixels)!=Error::Ok) {
                    Serial.println("ERROR: diagnostic render");
                    continue;
                }
                owner.display_.present();
                owner.shown_.page=cmd=='1'?2:cmd=='2'?3:1;
                owner.shown_.demo=true;
                owner.shown_.bars=false;
                Serial.printf("FRAME %c us=%lld\n",cmd,esp_timer_get_time()-start);
            }
        }
        if(owner.ready_) owner.service();
        if(owner.ready_ && millis()-owner.lastRetry_>=2000) owner.save();
    }
}
bool SystemManager::loadConfig() {
    if(!storage_.begin()) return false;
    static cfg::ConfigurationManager manager(storage_,layout_);
    config_=&manager;
    if(!manager.available()) return false;
    if(!manager.recover()) {
        uint16_t prior=0;
        Preferences legacy;
        if(legacy.begin("motto-ui",true)) {
            if(controls_.restore(legacy.getUShort("settings",0))) prior=controls_.settings();
            legacy.end();
        }
        uint8_t mac[6];
        if(esp_read_mac(mac,ESP_MAC_WIFI_STA)!=ESP_OK) return false;
        char ssid[24];
        snprintf(ssid,sizeof ssid,"OfficeMotto-%02X%02X",mac[4],mac[5]);
        cfg::Secrets initial{};
        if(manager.defaults(cfg::factoryJson,strlen(cfg::factoryJson),initial,ssid,prior)!=cfg::Result::Ok) return false;
        Serial.println("CONFIG initialized");
    } else Serial.println("CONFIG recovered");
    manager.apply(controls_,millis());
    controls_.pages.index=0; // Boot follows configured order, even if ID 1 was moved.
    bootPages_=controls_.pages;
    saved_=controls_.settings();
    shown_=snapshot();
    return true;
}
void SystemManager::initializeScreen() {
    stage_="memory";
    psramBytes_=psramFound() ? esp_spiram_get_size() : 0;
    report();
    if(ESP.getFlashChipSize()!=hw::flashBytes || psramBytes_!=hw::psramBytes) { Serial.println("ERROR: expected 16MiB flash / 8MiB PSRAM; stopped"); return; }
    stage_="display";
    if(!display_.init() || !backlight_.init()) { Serial.println("ERROR: LCD/framebuffer/PWM init"); return; }
    // Never format automatically: preserve settings and diagnose absent image.
    stage_="mount";
    report();
    if(!LittleFS.begin(false,"/littlefs",10,"littlefs")) { Serial.println("ERROR: LittleFS mount; no auto-format"); return; }
    stage_="font";
    report();
    if(!font_.open(app::fontPath)) { Serial.println("ERROR: TTF stream open"); return; }
    stage_="config";
    if(!loadConfig()) { Serial.println("ERROR: config initialization"); return; }
    stage_="render";
    report();
    Page page=StartupScreen::page();
    int64_t start=esp_timer_get_time(); Layout result;
    auto error=layout_.startupLayout(result);
    int64_t measured=esp_timer_get_time();
    if(error==Error::Ok) error=layout_.render(page,result,display_.frame(),app::framePixels);
    int64_t rendered=esp_timer_get_time();
    if(error!=Error::Ok) { Serial.printf("ERROR: render=%d\n",int(error)); return; }
    display_.setRotation(shown_.bits&256?180:0);
    display_.present(); backlight_.setLevel(shown_.bits&255);
    firstFrameMs_=millis();
    measureUs_=measured-start;
    rasterUs_=rendered-measured;
    lcdUs_=esp_timer_get_time()-rendered;
    stage_="splash";
    splashPending_=true;
}
void SystemManager::beginWhite() {
    splashPending_=false;
    memset(display_.frame(),0xff,app::frameBytes);
    splashElapsed_=millis()-firstFrameMs_;
    display_.present();
    whiteStart_=millis();
    stage_="white";
    // LCD holds pure white while the first enabled page is rendered offscreen.
    Layout result;
    auto page=config_->page(shown_.page);
    if(layout_.layout(page,result)!=Error::Ok ||
       layout_.render(page,result,display_.frame(),app::framePixels)!=Error::Ok) {
        stage_="motto-error";
        Serial.println("ERROR: first motto");
        return;
    }
    whitePending_=true;
}
void SystemManager::finishStartup() {
    whitePending_=false;
    whiteElapsed_=millis()-whiteStart_;
    display_.present();
    stage_="ready"; ready_=true;
    controls_.slide.since=millis();
    buttons_.cancel(millis());
    remote_=controls_;
    initialized_.store(true);
    wifi_.start(*config_);
    Serial.printf("WEB %s %s %s\n",web_.begin()?"ready":"failed",wifi_.mode(),wifi_.ip);
    report();
    Serial.println("d=demo, t=default, ?=status");
}
SystemManager::Request SystemManager::snapshot() const {
    return {controls_.settings(),controls_.pages.current(),demo_,
            uint8_t(controls_.help.number),bars_};
}
void SystemManager::save() {
    lastRetry_=millis();
    if(saved_==shown_.bits) return;
    if(config_->saveButtons(shown_.bits)==cfg::Result::Ok) saved_=shown_.bits;
    else Serial.println("ERROR: settings save, retry pending");
}
void SystemManager::service() {
    bool refresh=wifi_.poll(*config_);
    if(!pending_.load()) {
        remote_.restore(shown_.bits);
        remote_.help.number=shown_.help;
        remote_.pages.select(shown_.page);
        if(web_.tick(*config_,wifi_,remote_,refresh)) {
            pending_.store(true);
            saved_=remote_.settings();
            xQueueOverwrite(changes_,&remote_);
            execute({saved_,remote_.pages.current(),false,shown_.help,false},true);
            return;
        }
    }
    if(refresh && shown_.help==5) execute(shown_,true);
}
void SystemManager::execute(Request next,bool force) {
    const auto start=esp_timer_get_time();
    const bool rotated=(next.bits^shown_.bits)&256;
    const bool redraw=force || next.page!=shown_.page || next.demo!=shown_.demo || next.help!=shown_.help || next.bars!=shown_.bars;
    if(redraw && next.bars) {
        for(int y=0;y<app::height;++y) for(int x=0;x<app::width;++x)
            display_.frame()[y*app::width+x]=x<106?app::rgb565(app::red):x<213?app::rgb565(app::blue):0xffff;
    } else if(redraw && next.help==5) {
        if(!wifi_.draw(font_,display_.frame())) Serial.println("ERROR: network help");
    } else if(redraw && next.help) {
        if(!networkHelp::instructions(font_,display_.frame(),HelpManager::page(next.help))) {
            Serial.println("ERROR: help render");
            return;
        }
    } else if(redraw) {
        Page page=next.demo?sample(next.page==1?'3':next.page==2?'1':'2'):config_->page(next.page);
        Layout l;
        auto error=layout_.layout(page,l);
        if(error==Error::Ok) error=layout_.render(page,l,display_.frame(),app::framePixels);
        if(error!=Error::Ok) { Serial.printf("ERROR: render=%d\n",int(error)); return; }
    }
    if(rotated) display_.setRotation(next.bits&256?180:0);
    if(rotated || redraw) display_.present();
    if((next.bits&255)!=(shown_.bits&255)) backlight_.setLevel(next.bits&255);
    shown_=next;
    Serial.printf("FRAME %u help=%u us=%lld\n",next.page,next.help,esp_timer_get_time()-start);
    save();
    report();
}
void SystemManager::tick() {
    if(!commands_) return;
    uint32_t now=millis();
    if(!initialized_.load()) {
        if(Serial.available() && Serial.read()=='?') {
            char status='?';
            xQueueSend(commands_,&status,0);
        }
        return;
    }
    Controls incoming;
    if(xQueueReceive(changes_,&incoming,0)) {
        if(incoming.reverse!=controls_.reverse) buttons_.cancel(now);
        incoming.help=controls_.help;
        incoming.slide.since=now;
        controls_=incoming;
        bootPages_=incoming.pages;
        demo_=bars_=false;
        auto applied=snapshot();
        xQueueOverwrite(updates_,&applied);
        pending_.store(false);
    }
    auto before=snapshot();
    buttons_.poll(now,!digitalRead(hw::button1),!digitalRead(hw::button2),
        [&](int pin,Gesture event) {
            bars_=false;
            return controls_.dispatch(pin,event,now);
        });
    if(Serial.available()) {
        int c=Serial.read();
        if(c=='?' || c=='w' || (!controls_.help.number && c>='1' && c<='3')) {
            char cmd=char(c);
            if(xQueueSend(commands_,&cmd,0)!=pdTRUE) ++rejected_;
        }
        if(c=='h') {
            controls_.help.number=controls_.help.number?0:5;
            bars_=false;
            controls_.slide.since=now;
            buttons_.cancel(now);
        }
        if(c=='r'||c=='n') {
            if(controls_.reverse!=(c=='r')) buttons_.cancel(now);
            controls_.reverse=c=='r';
        }
        if(!controls_.help.number) {
            if(c=='b') controls_.cycle();
            if(c=='c') bars_=true;
            if(c=='d'||c=='t') {
                const PageManager::Item demo[]={{1,true},{2,true},{3,true}};
                demo_=c=='d';
                if(demo_) controls_.pages.reconcile(demo,3);
                else { controls_.pages=bootPages_; restoreRequested_=true; }
                controls_.slide.since=now;
                bars_=false;
            }
        }
    }
    controls_.tick(now);
    auto next=snapshot();
    if(next.bits!=before.bits || next.page!=before.page || next.demo!=before.demo ||
       next.help!=before.help || next.bars!=before.bars || restoreRequested_)
        xQueueOverwrite(updates_,&next);
    restoreRequested_=false;
    if(rejected_ && Serial.availableForWrite()>=32) {
        Serial.printf("BUSY rejected=%lu\n",rejected_);
        rejected_=0;
    }
    if(now-lastReport_>=10000) {
        lastReport_=now;
        char status='?';
        xQueueSend(commands_,&status,0);
    }
}
