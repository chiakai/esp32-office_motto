#pragma once
#include "FontManager.h"
#include <cstring>
namespace networkHelp {
inline bool label(FontManager& font,uint16_t* frame,const char* text,int center,int y,int width,unsigned size,uint32_t color=app::blue) {
    LineLayout l;
    for(;size>=8;--size) {
        if(font.measure(text,size,l.bounds)!=Error::Ok) return false;
        if(l.bounds.width()>width) continue;
        l.size=size;
        l.x=center-l.bounds.width()/2-l.bounds.left;
        l.baseline=y-l.bounds.height()/2-l.bounds.top;
        return font.rasterize({text,color},l,frame,app::framePixels)==Error::Ok;
    }
    return false;
}
inline bool instructions(FontManager& font,uint16_t* frame,const Page& page) {
    memset(frame,255,app::frameBytes);
    if(page.count!=3) return false;
    for(unsigned i=0;i<3;++i)
        if(!label(font,frame,page.lines[i].text,160,33+52*i,312,app::helpSize,page.lines[i].color)) return false;
    return true;
}
inline bool render(FontManager& font,uint16_t* frame,const char* mode,const char* ip) {
    memset(frame,255,app::framePixels*sizeof(uint16_t));
    int x=*ip?230:160;
    return label(font,frame,"網路 5/5",x,33,166,app::helpSize) &&
           label(font,frame,*ip?(!strcmp(mode,"AP")?"掃碼連熱點":"掃碼開網頁"):mode,x,78,166,app::helpSize) &&
           label(font,frame,*ip?ip:"等待連線",x,128,166,app::helpSize);
}
inline bool payload(char (&out)[96],const char* ip,const char* ssid) {
    out[0]=0;
    if(!*ip || strlen(ip)>15) return false;
    if(!ssid) return snprintf(out,sizeof out,"http://%s/",ip)>0;
    if(!*ssid || strlen(ssid)>32) return false;
    strcpy(out,"WIFI:T:nopass;S:");
    char* p=out+strlen(out);
    for(;*ssid;++ssid) {
        if(strchr("\\;,:\"",*ssid)) *p++='\\';
        *p++=*ssid;
    }
    strcpy(p,";;");
    return true;
}
}
