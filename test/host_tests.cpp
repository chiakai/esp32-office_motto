#include "TextLayoutEngine.h"
#include <cassert>
#include "NetworkHelp.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <vector>
#include <string>
#ifdef NDEBUG
#error Host tests require active assertions
#endif
static void check(Page page, TextLayoutEngine& engine, FontManager& font) {
    Layout l; assert(engine.layout(page,l)==Error::Ok);
    int previous=0;
    for (unsigned i=0;i<page.count;++i) {
        auto& a=l.lines[i]; int left=a.x+a.bounds.left, top=a.baseline+a.bounds.top;
        assert(left>=4 && left+a.bounds.width()<=316);
        assert(top>=4 && top+a.bounds.height()<=166);
        assert(abs(2*left+a.bounds.width()-320)<=1);
        if(i) assert(top-previous==2);
        previous=top+a.bounds.height();
        assert(a.size==(page.smallFirstLine && page.count>1 && i==0 ? unsigned(std::max(1,int(l.baseSize*4+5)/10)) : l.baseSize));
    }
    assert(abs(l.lines[0].baseline+l.lines[0].bounds.top+previous-170)<=1);
    // Exhaustive independent feasibility check above the chosen size.
    unsigned max=page.smallFirstLine && page.count==1 ? 50 : 162;
    for(unsigned s=l.baseSize+1;s<=max;++s) {
        bool fits=true; int height=(page.count-1)*2;
        for(unsigned i=0;i<page.count;++i) {
            Bounds b; unsigned size=page.smallFirstLine && page.count>1 && i==0 ? std::max(1u,(s*4+5)/10) : s;
            auto e=font.measure(page.lines[i].text,size,b);
            if(e!=Error::Ok || b.width()>312) fits=false;
            height+=b.height();
        }
        assert(!fits || height>162);
    }
    std::vector<uint16_t> guarded(app::framePixels+2,0x1234);
    assert(engine.render(page,l,guarded.data()+1,app::framePixels)==Error::Ok);
    assert(guarded.front()==0x1234 && guarded.back()==0x1234);
    for(int y=0;y<170;++y) for(int x=0;x<320;++x)
        if(x<4 || x>=316 || y<4 || y>=166) assert(guarded[1+y*320+x]==0xffff);
    printf("layout lines=%u small=%d size=%u PASS\n",page.count,page.smallFirstLine,l.baseSize);
}
#include "control_cases.h"
#include "config_cases.h"
#include "web_cases.h"
static void savePreview(const std::string& name,const std::vector<uint16_t>& frame) {
    std::ofstream ppm("test/.build/"+name+".ppm",std::ios::binary);
    ppm<<"P6\n320 170\n255\n";
    for(auto c:frame) {
        const char rgb[]={char(((c>>11)&31)*255/31),char(((c>>5)&63)*255/63),char((c&31)*255/31)};
        ppm.write(rgb,3);
    }
    ppm.close();
    assert(ppm);
}

int main() {
    testControls();
    static_assert(app::rgb565(app::blue)==0x01f3,"blue");
    static_assert(app::rgb565(app::red)==0x8064,"red");
    assert(app::blend(app::red,0)==0xffff && app::blend(app::blue,255)==0x01f3);
    FontManager font; assert(!font.open("missing.ttf"));
    assert(font.open("data/fonts/OfficeMottoCJK-Bold.ttf")); TextLayoutEngine engine(font);
    Page p; p.count=1; p.lines[0]={"繁體简体 English 123，。",app::blue}; check(p,engine,font);
    p.count=2; p.lines[1]={"意見接受",app::red}; check(p,engine,font);
    p.count=3; p.lines[2]={"態度照舊",app::red}; check(p,engine,font);
    p.smallFirstLine=true; check(p,engine,font); p.count=2; check(p,engine,font);
    p.count=1; p.lines[0].text="Hi"; check(p,engine,font);
    Layout l; assert(engine.layout(p,l)==Error::Ok && l.baseSize==50);
    std::string longText(256,'W'); p.lines[0].text=longText.c_str(); check(p,engine,font);
    p.smallFirstLine=false; p.lines[0].text="j(f) Ágy"; check(p,engine,font);
    Bounds b; assert(font.measure("j",50,b)==Error::Ok && b.left<0);
    for(auto bad : {"\xc0\xaf","\xed\xa0\x80","\xf4\x90\x80\x80","\xe4\xb8","\x80","a\nb",""}) {
        std::array<uint32_t,256> cp{}; size_t count; assert(FontManager::decode(bad,cp,count)==Error::InvalidText);
    }
    longText+='W'; p.lines[0].text=longText.c_str(); assert(engine.layout(p,l)==Error::InvalidText);
    p.lines[0].text="   "; assert(engine.layout(p,l)!=Error::Ok);
    p.lines[0].text="\xf4\x8f\xbf\xbf"; assert(engine.layout(p,l)==Error::MissingGlyph);
    p.count=0; assert(engine.layout(p,l)==Error::InvalidPage);
    p.count=4; assert(engine.layout(p,l)==Error::InvalidPage);
    p.count=1; p.lines[0]={"A",0}; assert(engine.layout(p,l)==Error::InvalidPage);
    // Default PoC preview from the exact C++ renderer.
    p.count=3; p.smallFirstLine=true; p.lines={Line{"DON'T ADVISE ME",app::blue},Line{"意見接受",app::blue},Line{"態度照舊",app::red}};
    assert(engine.layout(p,l)==Error::Ok);
    std::vector<uint16_t> frame(app::framePixels); assert(engine.render(p,l,frame.data(),frame.size())==Error::Ok);
    savePreview("preview",frame);
    const auto reference=frame;
    auto hits=font.hits();
    assert(engine.render(p,l,frame.data(),frame.size())==Error::Ok && frame==reference);
    assert(font.hits()>hits);
    p.lines[2].color=app::blue;
    assert(engine.render(p,l,frame.data(),frame.size())==Error::Ok && frame!=reference);
    assert(std::find(frame.begin(),frame.end(),app::rgb565(app::red))==frame.end());
    for(int c=33;c<=126;++c) {
        char text[]={char(c),0};
        LineLayout a{}; a.size=42; a.x=80; a.baseline=90;
        assert(font.measure(text,a.size,a.bounds)==Error::Ok);
        assert(font.rasterize({text,app::red},a,frame.data(),frame.size())==Error::Ok);
    }
    assert(font.evictions()>0);
    p.lines[2].color=app::red;
    assert(engine.render(p,l,frame.data(),frame.size())==Error::Ok && frame==reference);
    font.close(); assert(font.open("data/fonts/OfficeMottoCJK-Bold.ttf"));
    assert(!font.hits() && !font.evictions());
    assert(engine.render(p,l,frame.data(),frame.size())==Error::Ok && frame==reference);
    puts("TC-P20 cache/recolor/eviction/reopen PASS");
    for(unsigned i=1;i<=4;++i) assert(networkHelp::instructions(font,frame.data(),HelpManager::page(i)));
    char url[96];
    assert(networkHelp::payload(url,"255.255.255.255",nullptr) && !strcmp(url,"http://255.255.255.255/"));
    assert(!networkHelp::payload(url,"",nullptr) && !*url);
    assert(networkHelp::payload(url,"192.168.4.1","A;B:C\\D") && !strcmp(url,"WIFI:T:nopass;S:A\\;B\\:C\\\\D;;"));
    assert(networkHelp::payload(url,"192.168.4.1",std::string(32,';').c_str()) && strlen(url)<=84);
    assert(!networkHelp::payload(url,"192.168.4.1",std::string(33,'a').c_str()));
    for(auto ip:{"192.168.4.1","255.255.255.255",""}) {
        assert(networkHelp::render(font,frame.data(),*ip?"AP":"STA...",ip));
        for(int y=0;y<170;y++) for(int x=0;x<(*ip?144:64);x++) assert(frame[y*320+x]==65535);
    }
    puts("TC-P50 Help URL and FreeType PASS");
    Page splash=StartupScreen::page();
    assert(splash.count==2 && !splash.smallFirstLine);
    assert(!strcmp(splash.lines[0].text,"Office Motto") && !strcmp(splash.lines[1].text,"工作真言"));
    Layout logo;
    assert(engine.startupLayout(logo)==Error::Ok);
    assert(engine.render(splash,logo,frame.data(),frame.size())==Error::Ok);
    savePreview("startup",frame);
    printf("title %dx%d em=%u small=%u\n",logo.lines[0].bounds.width(),logo.lines[0].bounds.height(),logo.baseSize,logo.lines[1].size);
    assert(logo.lines[0].bounds.height()==57 && logo.lines[1].size==(logo.baseSize*4+5)/10);
    for(int i=0;i<2;++i) {
        auto line=logo.lines[i];
        assert(abs(2*(line.x+line.bounds.left)+line.bounds.width()-320)<=1);
        for(int j=0;j<2;j++) {
            int ink=0;
            for(int y=line.baseline+line.bounds.top;y<line.baseline+line.bounds.bottom;y++)
                for(int x=40+160*j;x<120+160*j;x++)
                    ink+=frame[y*320+x]==app::rgb565(i==j?app::blue:app::red);
            assert(ink>10);
        }
    }
    uint32_t startMs=UINT32_MAX-100;
    assert(!StartupScreen::elapsed(startMs,startMs+2999) && StartupScreen::elapsed(startMs,startMs+3000));
    assert(!StartupScreen::whiteElapsed(startMs,startMs+999) && StartupScreen::whiteElapsed(startMs,startMs+1000));
    puts("TC-P54 splash PASS");
    FakeDisk factoryDisk;
    cfg::ConfigurationManager factory(factoryDisk,engine);
    assert(factory.defaults(cfg::factoryJson,cfg::sample.size(),{},"OfficeMotto-1234")==cfg::Result::Ok);
    cfg::ConfigurationManager loaded(factoryDisk,engine);
    assert(loaded.recover());
    Controls defaults;
    loaded.apply(defaults,0);
    assert(defaults.pages.count==25 && defaults.brightness==90 && defaults.slide.enabled && defaults.slide.interval==5000);
    assert(loaded.snapshot()["network"]["ap"]["ssid"]=="OfficeMotto-1234");
    for(unsigned id=1;id<=25;++id) {
        auto motto=loaded.page(id);
        Layout layout;
        assert(engine.layout(motto,layout)==Error::Ok);
        assert(engine.render(motto,layout,frame.data(),frame.size())==Error::Ok);
        savePreview("motto-"+std::to_string(id),frame);
    }
    puts("TC-P58 factory and render 25 pages PASS");
    testConfig(engine);
    webTest::run(engine);
    puts("TC-005..011 host, TC-013 host, TC-P01 UTF-8/errors/lifecycle: PASS");
}
