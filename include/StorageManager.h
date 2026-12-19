#pragma once
#include <cstdint>
#include <cstring>
#include <cstddef>

namespace cfg {
constexpr size_t limit=65536;
struct Secrets { char sta[64]{}, ap[64]{}; };
struct Record {
    uint32_t generation=0;
    Secrets secrets{};
};
struct Marker {
    uint32_t generation=0, jsonCRC=0, recordCRC=0, checksum=0;
};
inline uint32_t crc(const void* data,size_t len) {
    auto bytes=static_cast<const uint8_t*>(data);
    uint32_t v=~0u;
    while(len--) {
        v^=*bytes++;
        for(int i=0;i<8;i++) v=(v>>1)^((v&1)?0xedb88320u:0u);
    }
    return ~v;
}
struct Backend {
    virtual bool jsonWrite(int slot,const char* data,size_t n)=0;
    virtual size_t jsonRead(int slot,char* data,size_t cap)=0;
    virtual bool put(int slot,bool marker,const void* data,size_t n)=0;
    virtual bool get(int slot,bool marker,void* data,size_t n)=0;
    virtual ~Backend()=default;
};

// Each slot has its own final NVS marker. An interrupted stage cannot
// invalidate the active marker, and unmarked data is never considered.
class StorageManager {
    Backend& io;
    int active=-1;
    uint32_t highest=0;
    bool marker(int slot,Marker& m) {
        return io.get(slot,true,&m,sizeof m) && m.generation &&
            m.checksum==crc(&m,offsetof(Marker,checksum));
    }
public:
    explicit StorageManager(Backend& backend):io(backend){}
    template<class Accept>
    bool recover(char* scratch,Accept accept) {
        Marker m[2]{};
        bool valid[2]={marker(0,m[0]),marker(1,m[1])};
        for(int i=0;i<2;i++) if(valid[i] && m[i].generation>highest) highest=m[i].generation;
        int slot=valid[1] && m[1].generation==highest?1:0;
        for(int i=0;i<2;i++,slot^=1) {
            if(!valid[slot]) continue;
            Record rec{};
            const auto& mark=m[slot];
            if(!io.get(slot,false,&rec,sizeof rec) || rec.generation!=mark.generation ||
               crc(&rec,sizeof rec)!=mark.recordCRC || rec.secrets.ap[63] || rec.secrets.sta[63]) continue;
            size_t n=io.jsonRead(slot,scratch,limit);
            if(n && crc(scratch,n)==mark.jsonCRC && accept(scratch,n,rec.secrets)) {
                active=slot;
                return true;
            }
        }
        return false;
    }
    bool commit(const char* data,size_t n,const Secrets& secrets,char* scratch) {
        if(!n || n>limit || highest==UINT32_MAX) return false;
        int slot=active==0?1:0;
        Record rec{highest+1,secrets},check{};
        Marker m{rec.generation,crc(data,n),crc(&rec,sizeof rec),0};
        m.checksum=crc(&m,offsetof(Marker,checksum));
        if(!io.jsonWrite(slot,data,n) || !io.put(slot,false,&rec,sizeof rec) ||
           io.jsonRead(slot,scratch,limit)!=n || memcmp(data,scratch,n) ||
           !io.get(slot,false,&check,sizeof check) || memcmp(&rec,&check,sizeof rec) ||
           !io.put(slot,true,&m,sizeof m)) return false;
        active=slot;
        highest=m.generation;
        return true;
    }
};
}
