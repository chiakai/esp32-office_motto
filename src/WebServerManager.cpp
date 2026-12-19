#include "WebServerManager.h"
#include "Version.h"
#include <LittleFS.h>
#include <mbedtls/pkcs5.h>
#include <esp_system.h>
#include <string_view>
extern const char home[] asm("_binary_data_web_index_html_start");
namespace {
struct Password { uint8_t salt[16],hash[32]; };
void randomHex(char* dest) {
    uint8_t bytes[16];
    esp_fill_random(bytes,sizeof bytes);
    for(auto b:bytes) { sprintf(dest,"%02x",b); dest+=2; }
}
bool derive(Password& record,const char* password) {
    mbedtls_md_context_t ctx;
    mbedtls_md_init(&ctx);
    bool ok=!mbedtls_md_setup(&ctx,mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),1) &&
        !mbedtls_pkcs5_pbkdf2_hmac(&ctx,(const unsigned char*)password,strlen(password),
            record.salt,sizeof record.salt,12000,sizeof record.hash,record.hash);
    mbedtls_md_free(&ctx);
    return ok;
}
bool equal(const void* a,const void* b,size_t n) {
    volatile unsigned diff=0;
    for(size_t i=0;i<n;i++) diff|=((const uint8_t*)a)[i]^((const uint8_t*)b)[i];
    return diff==0;
}
bool header(httpd_req_t* req,const char* name,const char* value) {
    char s[96]{};
    return *value && httpd_req_get_hdr_value_str(req,name,s,sizeof s)==ESP_OK &&
           strlen(s)==strlen(value) && equal(s,value,strlen(value));
}
esp_err_t failure(httpd_req_t* req,int code) {
    const char* reason=code==401?"401 Unauthorized":code==403?"403 Forbidden":
        code==404?"404 Not Found":code==409?"409 Conflict":code==413?"413 Payload Too Large":
        code==422?"422 Unprocessable Entity":code==429?"429 Too Many Requests":
        code==507?"507 Insufficient Storage":code==500?"500 Internal Server Error":"400 Bad Request";
    httpd_resp_set_status(req,reason);
    char msg[192];
    snprintf(msg,sizeof msg,R"({"error":{"code":"HTTP_%d","field":"request","message":"%s"}})",code,reason);
    httpd_resp_sendstr(req,msg);
    return ESP_FAIL; // Close even when an oversized body remains unread.
}
}
bool WebServerManager::setPassword(const char* pass) {
    Password record{};
    esp_fill_random(record.salt,sizeof record.salt);
    return derive(record,pass) && auth.putBytes("admin",&record,sizeof record)==sizeof record;
}
bool WebServerManager::verify(const char* pass) {
    Password record{};
    if(auth.getBytesLength("admin")!=sizeof record ||
       auth.getBytes("admin",&record,sizeof record)!=sizeof record) return false;
    Password attempt=record;
    return derive(attempt,pass) && equal(record.hash,attempt.hash,sizeof record.hash);
}
bool WebServerManager::begin() {
    jobs=xQueueCreate(1,sizeof(httpd_req_t*));
    done=xSemaphoreCreateBinary();
    image=(uint16_t*)ps_malloc(app::framePixels*2);
    body=(char*)ps_malloc(cfg::limit+1);
    out=(char*)ps_malloc(cfg::limit+1);
    if(!jobs || !done || !image || !body || !out || !auth.begin("motto-access",false)) return false;
    if(!auth.isKey("admin") && !setPassword("admin")) return false;
    // Keep LittleFS in sync on firmware-only upgrades. Serve the immutable build.
    auto file=LittleFS.open("/web/index.html","r");
    bool same=file && file.size()==strlen(home);
    for(size_t i=0;same && i<file.size();) {
        size_t n=std::min(size_t(512),file.size()-i);
        same=file.read((uint8_t*)out,n)==n && !memcmp(home+i,out,n);
        i+=n;
    }
    file.close();
    if(!same) {
        if(!LittleFS.exists("/web")) LittleFS.mkdir("/web");
        file=LittleFS.open("/web/index.html","w");
        if(!file || file.print(home)!=strlen(home)) Serial.println("Web FS mirror unavailable");
        file.close();
    }
    httpd_config_t options=HTTPD_DEFAULT_CONFIG();
    options.uri_match_fn=httpd_uri_match_wildcard;
    options.lru_purge_enable=true;
    options.recv_wait_timeout=3;
    options.send_wait_timeout=3;
    options.stack_size=8192;
    options.max_resp_headers=12;
    if(httpd_start(&server,&options)!=ESP_OK) return false;
    for(auto method:{HTTP_GET,HTTP_POST,HTTP_PUT,HTTP_DELETE}) {
        httpd_uri_t uri{};
        uri.uri="/*"; uri.method=method; uri.handler=serve; uri.user_ctx=this;
        if(httpd_register_uri_handler(server,&uri)!=ESP_OK) {
            httpd_stop(server); server=nullptr; return false;
        }
    }
    return true;
}
esp_err_t WebServerManager::serve(httpd_req_t* r) {
    return static_cast<WebServerManager*>(r->user_ctx)->handle(r);
}
esp_err_t WebServerManager::handle(httpd_req_t* r) {
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    httpd_resp_set_hdr(r,"X-Content-Type-Options","nosniff");
    httpd_resp_set_hdr(r,"Content-Security-Policy","default-src 'self'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'");
    httpd_resp_set_type(r,"application/json");
    if(r->content_len>cfg::limit) return failure(r,413);
    if(!strcmp(r->uri,"/") && r->method==HTTP_GET && !r->content_len) {
        httpd_resp_set_type(r,"text/html; charset=utf-8");
        return httpd_resp_sendstr(r,home);
    }
    size_t received=0;
    uint32_t start=millis();
    while(received<r->content_len) {
        int n=httpd_req_recv(r,body+received,r->content_len-received);
        if(n<=0 || millis()-start>10000) return failure(r,400);
        received+=n;
    }
    body[received]=0;
    out[0]=0;
    login=download=binary=false;
    if(xQueueSend(jobs,&r,0)!=pdTRUE) return failure(r,409);
    xSemaphoreTake(done,portMAX_DELAY);
    memset(body,0,received);
    if(status>=400) return failure(r,status);
    if(status==201) httpd_resp_set_status(r,"201 Created");
    char set[96];
    if(login) {
        snprintf(set,sizeof set,"%s; SameSite=Strict; HttpOnly; Path=/",cookie);
        httpd_resp_set_hdr(r,"Set-Cookie",set);
    }
    if(download) httpd_resp_set_hdr(r,"Content-Disposition","attachment; filename=esp32-office_motto-config.json");
    if(binary) {
        httpd_resp_set_type(r,"application/octet-stream");
        return httpd_resp_send(r,(char*)image,app::framePixels*2);
    }
    return httpd_resp_sendstr(r,*out?out:"{}");
}
bool WebServerManager::tick(cfg::ConfigurationManager& config,WiFiManager& wifi,Controls& state,bool& redraw) {
    if(!server) return false;
    if(*cookie && millis()-active>=1800000) cookie[0]=0;
    if(action!=None && millis()-actionAt>=1250) {
        if(action==Restart) ESP.restart();
        wifi.start(config);
        redraw=true;
        action=None;
    }
    httpd_req_t* req;
    if(!xQueueReceive(jobs,&req,0)) return false;
    bool apply=false;
    status=route(req,config,wifi,state,apply);
    xSemaphoreGive(done);
    return apply;
}

int WebServerManager::route(httpd_req_t* req,cfg::ConfigurationManager& config,WiFiManager& wifi,Controls& state,bool& apply) {
    using namespace std;
    string_view path(req->uri);
    bool get=req->method==HTTP_GET,post=req->method==HTTP_POST,put=req->method==HTTP_PUT;
    bool signing=post && path=="/api/login";
    size_t n=req->content_len;
    uint32_t now=millis();
    if(*cookie && now-active>=1800000) cookie[0]=0;
    if(!signing) {
        if(!header(req,"Cookie",cookie)) return 401;
        if(!get && !header(req,"X-CSRF",csrf)) return 403;
        active=now;
    }
    if(!get && action!=None) return 409;
    if(n && !header(req,"Content-Type","application/json")) return 400;
    cfg::Doc input(n?cfg::docBytes:0);
    if(n && (!cfg::Syntax{}.valid(body,n) || deserializeJson(input,(const char*)body,n,DeserializationOption::NestingLimit(8)))) return 400;
    auto value=input.as<JsonVariantConst>();
    auto pass=value["password"].as<const char*>();
    if(signing || (put && path=="/api/password")) {
        if(!pass || !*pass || (!signing && strlen(pass)<12) || strlen(pass)>63 || value.size()!=1) return 422;
        if(signing) {
            if(failures>=5) {
                if(now-lockedAt<60000) return 429;
                failures=0;
            }
            if(!verify(pass)) { failures++; lockedAt=now; return 401; }
            failures=0;
        } else if(!setPassword(pass)) return 507;
        strcpy(cookie,"sid=");
        randomHex(cookie+4);
        randomHex(csrf);
        active=now;
        login=true;
        snprintf(out,cfg::limit,R"({"csrf":"%s"})",csrf);
        return 200;
    }
    if(post && path=="/api/logout") { cookie[0]=0; return 200; }
    auto live=config.snapshot();
    if(get) {
        if(path=="/api/status") {
            StaticJsonDocument<1536> d;
            d["mode"]=state.help.number?"Help":"Normal";
            d["version"]=firmwareVersion;
            d["display"]["currentPageId"]=state.pages.current();
            d["display"]["rotation"]=state.reverse?180:0;
            d["display"]["brightness"]=state.brightness;
            d["slideshow"]["enabled"]=state.slide.enabled;
            d["slideshow"]["running"]=state.slide.enabled && !state.help.number && state.pages.count>1;
            d["slideshow"]["intervalSeconds"]=state.slide.interval/1000;
            d["network"]["configuredMode"]=live["network"]["mode"];
            d["network"]["activeMode"]=wifi.mode();
            d["network"]["IP"]=wifi.ip;
            d["network"]["RSSI"]=wifi.signal();
            d["help"]["active"]=bool(state.help.number);
            d["help"]["currentPage"]=state.help.number;
            d["help"]["totalPages"]=5;
            serializeJson(d,out,cfg::limit);
        } else if(path=="/api/pages") serializeJson(live["pages"],out,cfg::limit);
        else if(path=="/api/config" || path=="/api/config/export") {
            download=path=="/api/config/export";
            if(!config.exportJson(out,cfg::limit+1)) return 500;
        } else return 404;
        return 200;
    }
    auto schedule=[&](Action op){action=op; actionAt=millis();};
    if(post && path=="/api/system/reboot") { schedule(Restart); return 200; }
    if(post && path=="/api/system/reset") {
        if(value["confirm"]!="RESET") return 409;
        uint8_t mac[6];
        if(esp_read_mac(mac,ESP_MAC_WIFI_STA)!=ESP_OK) return 500;
        char ssid[24];
        snprintf(ssid,sizeof ssid,"OfficeMotto-%02X%02X",mac[4],mac[5]);
        cfg::Secrets fresh{};
        if(config.defaults(cfg::factoryJson,strlen(cfg::factoryJson),fresh,ssid)!=cfg::Result::Ok) return 507;
        out[0]=0;
        if(!auth.remove("admin")) return 500;
        cookie[0]=0;
        schedule(Restart);
        config.apply(state,now);
        state.pages.index=0;
        apply=true;
        return 200;
    }
    auto idAfter=[&](string_view prefix)->uint32_t {
        if(path.substr(0,prefix.size())!=prefix) return 0;
        uint64_t id=0;
        for(char ch:path.substr(prefix.size())) {
            if(ch<'0'||ch>'9') return 0;
            id=id*10+ch-'0';
            if(id>UINT32_MAX) return 0;
        }
        return id;
    };
    if(post && path=="/api/display/next") { state.pages.next(); apply=true; return 200; }
    if(post && idAfter("/api/display/page/")) {
        if(!state.pages.select(idAfter("/api/display/page/"))) return 404;
        apply=true;
        return 200;
    }
    bool preview=post && path=="/api/display/preview";
    bool full=(put && path=="/api/config") || (post && path=="/api/config/import");
    bool create=post && path=="/api/pages";
    cfg::Doc doc(full?0:cfg::docBytes*2);
    if(!full) {
        if(!doc.set(live)) return 500;
        auto pages=doc["pages"].as<JsonArray>();
        if(preview || create) {
            if(preview) {
                if(now-lastPreview<500) return 429;
                lastPreview=now;
                pages.clear();
            }
            if(!pages.add(value)) return 500;
            if(preview && pages[0]["enabled"].is<bool>()) pages[0]["enabled"]=true;
        } else if(put && path=="/api/pages/order") {
            if(!value.is<JsonArrayConst>() || value.size()!=pages.size()) return 422;
            pages.clear();
            for(auto id:value.as<JsonArrayConst>()) {
                if(!id.is<uint32_t>()) return 422;
                for(auto p:live["pages"].as<JsonArrayConst>()) if(p["id"]==id) pages.add(p);
            }
            if(pages.size()!=value.size()) return 422;
        } else if(uint32_t id=idAfter("/api/pages/")) {
            size_t i=0;
            while(i<pages.size() && pages[i]["id"]!=id) ++i;
            if(i==pages.size()) return 404;
            if(req->method==HTTP_DELETE) pages.remove(i);
            else if(put && value["id"]==id) pages[i]=value;
            else return 422;
        } else if(put && path=="/api/network") doc["network"]=value;
        else if(put && path=="/api/slideshow") doc["slideshow"]=value;
        else if(put && (path=="/api/display/brightness" || path=="/api/display/rotation")) {
            auto key=path=="/api/display/brightness"?"brightness":"rotation";
            if(value.size()!=1 || !value.containsKey(key)) return 422;
            doc["display"][key]=value[key];
        } else return 404;
        if(doc.overflowed() || measureJson(doc)>cfg::limit) return 413;
        n=serializeJson(doc,body,cfg::limit+1);
        value=doc.as<JsonVariantConst>();
    }
    bool change=value["network"]!=live["network"];
    auto result=preview?config.preview(body,n,image):config.importJson(body,n,true);
    if(result==cfg::Result::Storage) return 507;
    if(result!=cfg::Result::Ok) return 422;
    if(preview) { binary=true; return 200; }
    config.apply(state,now);
    apply=true;
    if(change) { schedule(Reconnect); strcpy(out,R"({"reconnecting":true})"); }
    return create?201:200;
}
