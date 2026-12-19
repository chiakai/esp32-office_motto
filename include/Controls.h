#pragma once
#include "HardwareConfig.h"
#include "Types.h"

enum class Gesture { None, Single, Double, Long };
struct ButtonMapper {
    static bool first(int gpio,bool reverse) {
        return gpio==(reverse?hw::button2:hw::button1);
    }
};

class ButtonManager {
    static constexpr uint32_t debounce=30, window=500, hold=2000;
    struct Key {
        bool raw=false, down=false, pending=false, held=false;
        uint32_t edge=0, start=0, release=0;
        Gesture update(uint32_t now,bool pressed) {
            if(raw!=pressed) { raw=pressed; edge=now; }
            bool change=down!=raw && now-edge>=debounce;
            if(down && !held && now-start>=hold) {
                pending=false;
                held=true;
                if(change) down=false;
                return Gesture::Long;
            }
            if(change) {
                down=raw;
                if(down) {
                    start=now;
                    held=false;
                    if(pending && now-release>window) {
                        pending=false;
                        return Gesture::Single;
                    }
                } else if(!held) {
                    if(pending && now-release<=window) {
                        pending=false;
                        return Gesture::Double;
                    }
                    bool late=pending;
                    release=now;
                    pending=true;
                    if(late) return Gesture::Single;
                }
            }
            if(!down && pending && now-release>=window) {
                pending=false;
                return Gesture::Single;
            }
            return Gesture::None;
        }
    };
    Key keys[2]{};
    bool blocked=false;
    uint32_t quiet=0;
public:
    void cancel(uint32_t now) {
        keys[0]=keys[1]=Key{};
        blocked=true;
        quiet=now;
    }
    template<class Dispatch>
    void poll(uint32_t now,bool a,bool b,Dispatch dispatch) {
        if(blocked) {
            if(a||b) quiet=now;
            if(now-quiet>=debounce) blocked=false;
            return;
        }
        for(int i=0;i<2;++i) {
            auto g=keys[i].update(now,i?b:a);
            if(g!=Gesture::None && dispatch(i?hw::button2:hw::button1,g)) {
                cancel(now);
                break;
            }
        }
    }
};

struct PageManager {
    struct Item { uint32_t id; bool enabled; };
    uint32_t ids[app::maxPages]={1};
    unsigned count=1,index=0;
    uint32_t current() const { return ids[index]; }
    bool select(uint32_t id) {
        for(unsigned i=0;i<count;++i) if(ids[i]==id) { index=i; return true; }
        return false;
    }
    bool reconcile(const Item* items,unsigned n) {
        if(!items || !n || n>app::maxPages) return false;
        PageManager next;
        next.count=0;
        for(unsigned i=0;i<n;++i) {
            if(!items[i].id) return false;
            for(unsigned j=0;j<i;++j) if(items[i].id==items[j].id) return false;
            if(items[i].enabled) next.ids[next.count++]=items[i].id;
        }
        if(!next.count) return false;
        next.select(current());
        *this=next;
        return true;
    }
    void previous() { index=index?index-1:count-1; }
    void next() { index=(index+1)%count; }
};

struct SlideshowManager {
    bool enabled=false;
    uint32_t since=0,interval=5000;
    bool configure(bool on,unsigned seconds,uint32_t now) {
        if(!seconds || seconds>3600) return false;
        if(enabled!=on || interval!=seconds*1000) since=now;
        enabled=on;
        interval=seconds*1000;
        return true;
    }
    bool tick(uint32_t now,bool help,unsigned count) {
        if(!enabled || help || count<2 || now-since<interval) return false;
        since=now;
        return true;
    }
};

struct HelpManager {
    unsigned number=0;
    static Page page(unsigned n) {
        static const char* const lines[4][3]={
            {"標語換頁與輪播 1/5","單點 B1 上一組、B2 下一組","雙擊 B1：啟動或停止輪播"},
            {"亮度與方向 2/5","長按 B2 兩秒：調整亮度","亮度循環 30%、60%、90%"},
            {"旋轉與按鍵 3/5","雙擊 B2：旋轉 180 度","旋轉後 B1、B2 功能互換"},
            {"操作說明 4/5","單點 B1 上頁、B2 下頁","長按兩秒：B1 進入、B2 離開"}
        };
        Page p;
        if(n<1 || n>4) return p;
        p.count=3;
        for(unsigned i=0;i<3;++i)
            p.lines[i]={lines[n-1][i],n==4 && i==2?app::red:app::blue};
        return p;
    }
};

struct Controls {
    PageManager pages;
    SlideshowManager slide;
    HelpManager help;
    bool reverse=false;
    unsigned brightness=100;
    void cycle() { brightness=brightness>=90?30:brightness+30; }
    bool dispatch(int gpio,Gesture g,uint32_t now) {
        bool first=ButtonMapper::first(gpio,reverse);
        auto& h=help.number;
        if(h) {
            if(!first && g==Gesture::Long) { h=0; slide.since=now; return true; }
            if(g==Gesture::Single) {
                if(first && h>1) --h;
                if(!first && h<5) ++h;
            }
        } else if(g==Gesture::Single) {
            if(first) pages.previous();
            else pages.next();
            slide.since=now;
        } else if(first) {
            if(g==Gesture::Double) slide.configure(!slide.enabled,slide.interval/1000,now);
            if(g==Gesture::Long) { h=1; return true; }
        } else {
            if(g==Gesture::Long) cycle();
            if(g==Gesture::Double) { reverse=!reverse; return true; }
        }
        return false;
    }
    void tick(uint32_t now) {
        if(slide.tick(now,help.number,pages.count)) pages.next();
    }
    uint16_t settings() const { return brightness | (reverse?256:0) | (slide.enabled?512:0); }
    bool restore(uint16_t bits) {
        unsigned level=bits&255;
        if(bits>1023 || (level!=30 && level!=60 && level!=90 && level!=100)) return false;
        reverse=bits&256;
        slide.enabled=bits&512;
        brightness=level;
        return true;
    }
};
