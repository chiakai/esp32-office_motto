#pragma once
#include <string_view>
#include "Version.h"
// Host seam for production route(). Radio, HTTP parser, credential store and clock are fakes.
namespace cfg {
static const std::string sample=[] {
    std::ifstream file("docs/sample.json",std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(file)),{});
}();
static const char* factoryJson=sample.c_str();
}
namespace webTest {
enum { HTTP_GET,HTTP_POST,HTTP_PUT,HTTP_DELETE,ESP_MAC_WIFI_STA,ESP_OK=0 };
struct httpd_req_t {
    const char* uri;
    int method;
    size_t content_len;
    const char* sid;
    const char* token;
};
bool header(httpd_req_t* r,const char* name,const char* v) {
    const char* actual=!strcmp(name,"Cookie")?r->sid:!strcmp(name,"X-CSRF")?r->token:"application/json";
    return *v && !strcmp(v,actual);
}
uint32_t nowMs=2000;
uint32_t millis(){return nowMs;}
void randomHex(char* p){strcpy(p,"fixture");}
int esp_read_mac(uint8_t* mac,int){memset(mac,0,6);mac[5]=42;return 0;}
struct WiFiManager {
    const char* ip="192.168.4.1";
    const char* mode(){return "AP";}
    int signal(){return 0;}
};
struct WebServerManager {
    struct Auth { bool remove(const char*){return true;} } auth;
    char cookie[48]{},csrf[33]{},body[cfg::limit+1]{},out[cfg::limit+1]{};
    uint16_t image[app::framePixels]{};
    uint32_t active=0,lockedAt=0,lastPreview=0,actionAt=0;
    unsigned failures=0;
    bool login=false,download=false,binary=false;
    enum Action {None,Restart,Reconnect} action=None;
    std::string credential="admin";
    bool setPassword(const char* p){credential=p;return true;}
    bool verify(const char* s){return s==credential;}
    int route(httpd_req_t*,cfg::ConfigurationManager&,WiFiManager&,Controls&,bool&);
};
#include ".build/web_route.inc"
void run(TextLayoutEngine& engine) {
    FakeDisk disk;
    cfg::ConfigurationManager cfg(disk,engine);
    cfg::Secrets initial{};
    strcpy(initial.ap,"test-only-key");
    std::ifstream file("test/single_page.json",std::ios::binary);
    std::string data((std::istreambuf_iterator<char>(file)),{});
    assert(cfg.defaults(data.data(),data.size(),initial,"OfficeMotto-test",100)==cfg::Result::Ok);
    assert(!*cfg.wifiCredentials().ap);
    Controls state;
    WiFiManager net;
    static WebServerManager web;
    const char *sid="",*token="";
    auto request=[&](int method,const char* path,std::string content=""){
        bool apply=false;
        web.out[0]=0;
        strcpy(web.body,content.c_str());
        httpd_req_t r{path,method,content.size(),sid,token};
        return web.route(&r,cfg,net,state,apply);
    };
    assert(request(HTTP_GET,"/api/config")==401);
    assert(request(HTTP_POST,"/api/login",R"({"password":"admin"})")==200);
    sid=web.cookie;
    assert(request(HTTP_PUT,"/api/display/rotation",R"({"rotation":180})")==403 && !state.reverse);
    token=web.csrf;
    state.help.number=5;
    assert(request(HTTP_PUT,"/api/password",R"({"password":"admin"})")==422);
    assert(request(HTTP_PUT,"/api/password",R"({"password":"test-only-replacement"})")==200);
    assert(request(HTTP_POST,"/api/logout")==200);
    assert(request(HTTP_POST,"/api/login",R"({"password":"admin"})")==401);
    assert(request(HTTP_POST,"/api/login",R"({"password":"test-only-replacement"})")==200);
    puts("TC-P56 default and changed password routing PASS");
    assert(request(HTTP_PUT,"/api/display/rotation",R"({"rotation":180})")==200 && state.reverse && state.help.number==5);
    assert(request(HTTP_GET,"/api/status")==200 && strstr(web.out,"192.168.4.1"));
    assert(request(HTTP_GET,"/api/config/export")==200 && !strstr(web.out,"test-only-key"));
    std::string backup=web.out;
    std::string page=R"({"id":2,"enabled":true,"smallFirstLine":false,"lineCount":1,"lines":[{"text":"ABC","color":"#063F98"}]})";
    assert(request(HTTP_POST,"/api/display/preview",page)==200 && web.binary && state.pages.count==1);
    assert(request(HTTP_POST,"/api/display/preview",page)==429);
    assert(request(HTTP_POST,"/api/pages",page)==201 && state.pages.count==2);
    assert(request(HTTP_POST,"/api/pages",page)==422);
    assert(request(HTTP_PUT,"/api/pages/order","[2,1]")==200 && state.pages.ids[0]==2);
    assert(request(HTTP_DELETE,"/api/pages/1")==200 && state.pages.current()==2 && state.help.number==5);
    assert(request(HTTP_DELETE,"/api/pages/2")==422);
    assert(request(HTTP_POST,"/api/config/import",backup)==200 && state.pages.current()==1);
    assert(web.action==WebServerManager::None);
    assert(request(HTTP_POST,"/api/system/reset")==409);
    assert(request(HTTP_PUT,"/api/network",R"({"mode":"STA","sta":{"ssid":"test","password":"test-only-key"},"ap":{"ssid":"OfficeMotto-test"}})")==200);
    assert(web.action==WebServerManager::Reconnect);
    nowMs+=1800000;
    assert(request(HTTP_GET,"/api/status")==401);
    web.action=WebServerManager::None;
    assert(request(HTTP_POST,"/api/login",R"({"password":"test-only-replacement"})")==200);
    assert(request(HTTP_POST,"/api/system/reset",R"({"confirm":"RESET"})")==200);
    assert(web.action==WebServerManager::Restart && state.pages.count==25 && state.pages.current()==1);
    assert(state.brightness==90 && state.slide.enabled && state.slide.interval==5000);
    assert(cfg.snapshot()["network"]["ap"]["ssid"]=="OfficeMotto-002A");
    puts("TC-P53 route auth, CSRF, config, preview, Help PASS");
}
}
