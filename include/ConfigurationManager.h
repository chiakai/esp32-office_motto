#pragma once
#include <ArduinoJson.h>
#include "StorageManager.h"
#include "Controls.h"
#include "TextLayoutEngine.h"
#ifdef ARDUINO
#include <esp_heap_caps.h>
#endif

namespace cfg {
#ifdef ARDUINO
extern const char factoryJson[] asm("_binary_data_config_default_json_start");
#endif
struct Alloc {
    void* allocate(size_t n) {
#ifdef ARDUINO
        return heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
        return malloc(n);
#endif
    }
    void deallocate(void* p) { free(p); }
};
constexpr size_t docBytes=112*1024;
using Doc=BasicJsonDocument<Alloc>;
enum class Result { Ok, Invalid, Syntax, Size, Password, Text, Storage, Memory };

// ArduinoJson accepts extra syntax and duplicate members. Require one
// complete schema-shaped JSON value before building the document.
class Syntax {
    const char *p,*end;
    void ws() { while(p<end && (*p==' '||*p=='\t'||*p=='\r'||*p=='\n')) ++p; }
    bool take(char c) { ws(); if(p==end || *p!=c) return false; ++p; return true; }
    int hex4() {
        int v=0;
        for(int i=0;i<4;i++) {
            if(p==end) return -1;
            char c=*p++;
            int d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;
            if(d<0) return -1;
            v=v*16+d;
        }
        return v;
    }
    bool value(unsigned depth) {
        if(depth>7) return false;
        if(take('{')) {
            // Only known, unescaped ASCII field names are accepted.
            const char* names[8]{};
            size_t lengths[8]{},count=0;
            do {
                if(count==8 || !take('"')) return false;
                auto start=p;
                while(p<end && ((*p>='A'&&*p<='Z')||(*p>='a'&&*p<='z'))) ++p;
                size_t n=p-start;
                if(!n || p==end || *p++!='"' || !take(':')) return false;
                for(size_t i=0;i<count;i++) if(lengths[i]==n && !memcmp(start,names[i],n)) return false;
                names[count]=start;
                lengths[count++]=n;
                if(!value(depth+1)) return false;
            } while(take(','));
            return take('}');
        }
        if(take('[')) {
            do { if(!value(depth+1)) return false; } while(take(','));
            return take(']');
        }
        if(take('"')) {
            while(p<end) {
                unsigned char c=*p++;
                if(c=='"') return true;
                if(c<32) return false;
                if(c=='\\') {
                    if(p==end) return false;
                    char e=*p++;
                    if(e=='u') {
                        int u=hex4();
                        if(u<=0 || (u>=0xdc00 && u<=0xdfff)) return false;
                        if(u>=0xd800 && u<0xdc00) {
                            if(end-p<6 || *p++!='\\' || *p++!='u') return false;
                            int low=hex4();
                            if(low<0xdc00 || low>0xdfff) return false;
                        }
                    } else if(!strchr("\"\\/bfnrt",e)) return false;
                }
            }
            return false;
        }
        for(auto literal:{"true","false"}) {
            auto len=strlen(literal);
            if(size_t(end-p)>=len && !memcmp(p,literal,len)) { p+=len; return true; }
        }
        if(p==end || *p<'0' || *p>'9') return false;
        if(*p=='0') ++p;
        else while(p<end && *p>='0' && *p<='9') ++p;
        return true;
    }
public:
    bool valid(const char* data,size_t n) {
        p=data; end=data+n;
        if(memchr(data,0,n) || !value(0)) return false;
        ws();
        return p==end;
    }
};

class ConfigurationManager {
    StorageManager store;
    TextLayoutEngine& engine;
    Doc a{docBytes},b{docBytes};
    Doc *live=&a,*stage=&b;
    Secrets secrets{},pending{};
    char *out=nullptr,*scratch=nullptr;
    static bool fields(JsonVariantConst v,std::initializer_list<const char*> keys) {
        if(!v.is<JsonObjectConst>() || v.size()!=keys.size()) return false;
        for(auto key:keys) if(!v.containsKey(key)) return false;
        return true;
    }
    static bool text(JsonVariantConst v,size_t max,bool empty=false) {
        if(!v.is<const char*>()) return false;
        auto s=v.as<const char*>();
        if(!*s) return empty;
        std::array<uint32_t,app::maxLineBytes> cp;
        size_t count;
        return strlen(s)<=max && FontManager::decode(s,cp,count)==Error::Ok;
    }
    static Page view(JsonVariantConst v) {
        Page p;
        p.count=v["lineCount"].as<unsigned>();
        p.smallFirstLine=v["smallFirstLine"].as<bool>();
        for(unsigned i=0;i<p.count;i++) {
            auto line=v["lines"][i];
            p.lines[i]={line["text"].as<const char*>(),line["color"]=="#810D24"?app::red:app::blue};
        }
        return p;
    }
    Result parse(const char* data,size_t n,const Secrets& prior,bool allowPasswords) {
        if(n>limit) return Result::Size;
        if(!data || !n || !Syntax{}.valid(data,n)) return Result::Syntax;
        auto error=deserializeJson(*stage,data,n,DeserializationOption::NestingLimit(8));
        if(error) return error==DeserializationError::NoMemory?Result::Memory:Result::Syntax;
        auto root=stage->as<JsonObject>();
        auto d=root["display"],s=root["slideshow"],net=root["network"],pages=root["pages"];
        if(!fields(root,{"schemaVersion","deviceName","display","slideshow","network","pages"}) ||
           !root["schemaVersion"].is<unsigned>() || root["schemaVersion"]!=1 ||
           !text(root["deviceName"],256) || !fields(d,{"rotation","brightness"}) ||
           !d["rotation"].is<unsigned>() || (d["rotation"]!=0 && d["rotation"]!=180) ||
           !d["brightness"].is<unsigned>() || (d["brightness"]!=30 && d["brightness"]!=60 &&
           d["brightness"]!=90 && d["brightness"]!=100) ||
           !fields(s,{"enabled","intervalSeconds"}) || !s["enabled"].is<bool>() ||
           !s["intervalSeconds"].is<unsigned>() || s["intervalSeconds"]<1 || s["intervalSeconds"]>3600 ||
           !fields(net,{"mode","sta","ap"}) || (net["mode"]!="AP" && net["mode"]!="STA") ||
           !pages.is<JsonArray>() || !pages.size() || pages.size()>app::maxPages) return Result::Invalid;
        pending=prior;
        // Retain the old NVS record size for upgrades, discard legacy AP keys.
        memset(pending.ap,0,sizeof pending.ap);
        for(bool ap:{false,true}) {
            auto obj=net[ap?"ap":"sta"].as<JsonObject>();
            char* pass=ap?pending.ap:pending.sta;
            if(obj.containsKey("password")) {
                if(ap || !allowPasswords || !text(obj["password"],63) || strlen(obj["password"])<8)
                    return Result::Password;
                memset(pass,0,64);
                strcpy(pass,obj["password"]);
                obj.remove("password");
            }
            if(!fields(obj,{"ssid"}) || !text(obj["ssid"],32,!ap && net["mode"]=="AP"))
                return Result::Invalid;
            if(!ap && net["mode"]=="STA" && !*pass) return Result::Password;
        }
        PageManager::Item list[app::maxPages]{};
        unsigned i=0;
        for(JsonVariantConst v:pages.as<JsonArrayConst>()) {
            if(!fields(v,{"id","enabled","lineCount","smallFirstLine","lines"}) ||
               !v["id"].is<uint32_t>() || !v["enabled"].is<bool>() || !v["smallFirstLine"].is<bool>() ||
               !v["lineCount"].is<unsigned>() || !v["lines"].is<JsonArrayConst>() ||
               v["lines"].size()!=v["lineCount"].as<unsigned>() || !v["lines"].size() ||
               v["lines"].size()>app::maxLines) return Result::Invalid;
            list[i++]={v["id"].as<uint32_t>(),v["enabled"].as<bool>()};
            for(JsonVariantConst l:v["lines"].as<JsonArrayConst>())
                if(!fields(l,{"text","color"}) || !text(l["text"],app::maxLineBytes) ||
                   (l["color"]!="#063F98" && l["color"]!="#810D24")) return Result::Invalid;
            Layout layout;
            if(engine.validate(view(v),layout)!=Error::Ok) return Result::Text;
        }
        return PageManager{}.reconcile(list,i)?Result::Ok:Result::Invalid;
    }
    void publish() {
        std::swap(live,stage);
        secrets=pending;
    }
    Result persist() {
        size_t n=measureJson(*stage);
        if(stage->overflowed() || n>limit || serializeJson(*stage,out,limit+1)!=n) return Result::Memory;
        if(!store.commit(out,n,pending,scratch)) return Result::Storage;
        publish();
        return Result::Ok;
    }
public:
    ConfigurationManager(Backend& io,TextLayoutEngine& e):store(io),engine(e) {
        out=static_cast<char*>(Alloc{}.allocate(limit+1));
        scratch=static_cast<char*>(Alloc{}.allocate(limit+1));
    }
    ~ConfigurationManager(){ free(out); free(scratch); }
    ConfigurationManager(const ConfigurationManager&)=delete;
    bool available() const { return out && scratch && a.capacity() && b.capacity(); }
    bool recover() {
        return available() && store.recover(scratch,[&](const char* data,size_t n,const Secrets& sec){
            if(parse(data,n,sec,false)!=Result::Ok) return false;
            publish();
            return true;
        });
    }
    Result defaults(const char* data,size_t n,const Secrets& initial,const char* ssid,uint16_t legacy=0) {
        if(!available()) return Result::Memory;
        auto result=parse(data,n,initial,false);
        if(result!=Result::Ok) return result;
        if(!ssid || !*ssid || strlen(ssid)>32) return Result::Invalid;
        char copy[33];
        strcpy(copy,ssid);
        (*stage)["network"]["ap"]["ssid"]=copy;
        return legacy ? update(legacy) : persist();
    }
    const Secrets& wifiCredentials() const { return secrets; }
    Result preview(const char* data,size_t n,uint16_t* frame) {
        auto r=parse(data,n,secrets,false);
        if(r!=Result::Ok) return r;
        auto p=view((*stage)["pages"][0]);
        Layout l;
        return engine.layout(p,l)==Error::Ok && engine.render(p,l,frame,app::framePixels)==Error::Ok
            ?Result::Ok:Result::Text;
    }
    Result importJson(const char* data,size_t n,bool allowPasswords=false) {
        if(!available()) return Result::Memory;
        auto result=parse(data,n,secrets,allowPasswords);
        return result==Result::Ok?persist():result;
    }
    Result saveButtons(uint16_t bits) {
        if(!stage->set(*live)) return Result::Memory;
        pending=secrets;
        return update(bits);
    }
    JsonObjectConst snapshot() const { return live->as<JsonObjectConst>(); }
    size_t exportJson(char* dest,size_t cap) const {
        return dest && cap>measureJson(*live)?serializeJson(*live,dest,cap):0;
    }
    Page page(uint32_t id) const {
        for(auto p:snapshot()["pages"].as<JsonArrayConst>())
            if(p["id"]==id && p["enabled"]==true) return view(p);
        return {};
    }
    void apply(Controls& c,uint32_t now) const {
        auto root=snapshot();
        PageManager::Item list[app::maxPages]{};
        unsigned i=0;
        for(auto p:root["pages"].as<JsonArrayConst>())
            list[i++]={p["id"].as<uint32_t>(),p["enabled"].as<bool>()};
        c.pages.reconcile(list,i);
        c.reverse=root["display"]["rotation"]==180;
        c.brightness=root["display"]["brightness"].as<unsigned>();
        c.slide.configure(root["slideshow"]["enabled"],root["slideshow"]["intervalSeconds"],now);
    }
private:
    Result update(uint16_t bits) {
        Controls c;
        if(!c.restore(bits)) return Result::Invalid;
        auto root=stage->as<JsonObject>();
        root["display"]["rotation"]=c.reverse?180:0;
        root["display"]["brightness"]=c.brightness;
        root["slideshow"]["enabled"]=c.slide.enabled;
        return persist();
    }
};
}
