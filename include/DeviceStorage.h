#pragma once
#include "StorageManager.h"
#include <LittleFS.h>
#include <Preferences.h>

class DeviceStorage final:public cfg::Backend {
    Preferences kv;
    static const char* path(int i) { return i?"/config/b.json":"/config/a.json"; }
    static const char* key(int i,bool marker) {
        return marker?(i?"markB":"markA"):(i?"secretB":"secretA");
    }
public:
    bool begin() { return kv.begin("motto-config",false); }
    bool jsonWrite(int i,const char* p,size_t n) override {
        auto file=LittleFS.open(path(i),"w");
        if(!file) return false;
        bool ok=file.write(reinterpret_cast<const uint8_t*>(p),n)==n;
        file.flush();
        ok=ok && !file.getWriteError();
        file.close();
        return ok;
    }
    size_t jsonRead(int i,char* p,size_t cap) override {
        auto file=LittleFS.open(path(i),"r");
        if(!file || !file.size() || file.size()>cap) return 0;
        auto n=file.size();
        return file.read(reinterpret_cast<uint8_t*>(p),n)==n?n:0;
    }
    bool put(int i,bool marker,const void* data,size_t n) override {
        return kv.putBytes(key(i,marker),data,n)==n;
    }
    bool get(int i,bool marker,void* data,size_t n) override {
        auto k=key(i,marker);
        return kv.isKey(k) && kv.getBytesLength(k)==n && kv.getBytes(k,data,n)==n;
    }
};
