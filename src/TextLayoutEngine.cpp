#include "TextLayoutEngine.h"
#include <algorithm>
Error TextLayoutEngine::startupLayout(Layout& result) {
    result={};
    const auto page=StartupScreen::page();
    constexpr int target=(app::height+1)/3;
    constexpr int gap=14;
    auto& title=result.lines[0];
    auto& subtitle=result.lines[1];
    // Find the largest horizontal em that fits at the requested ink height.
    for(unsigned h=target;h<=app::maxSize;++h) {
        auto err=font_.measure(page.lines[0].text,h,title.bounds);
        if(err!=Error::Ok) return err;
        if(title.bounds.height()<target) continue;
        for(unsigned w=h;w>0;--w) {
            err=font_.measure(page.lines[0].text,h,title.bounds,w);
            if(err!=Error::Ok) return err;
            if(title.bounds.width()>app::width-2*app::margin) continue;
            result.baseSize=title.size=h;
            title.widthPx=w;
            subtitle.size=(h*4+5)/10;
            err=font_.measure(page.lines[1].text,subtitle.size,subtitle.bounds);
            if(err!=Error::Ok) return err;
            int y=(app::height-title.bounds.height()-gap-subtitle.bounds.height())/2;
            for(auto* line:{&title,&subtitle}) {
                line->x=(app::width-line->bounds.width())/2-line->bounds.left;
                line->baseline=y-line->bounds.top;
                y+=line->bounds.height()+gap;
            }
            return Error::Ok;
        }
    }
    return Error::NoFit;
}
Error TextLayoutEngine::layout(const Page& page, Layout& result) {
    return fit(page,result,page.smallFirstLine && page.count==1 ? app::singleSmallMax : app::maxSize);
}
Error TextLayoutEngine::validate(const Page& page,Layout& result) {
    // During bulk validation one legal size proves fit. Rendering still maximizes it.
    if(fit(page,result,12)==Error::Ok) return Error::Ok;
    return layout(page,result);
}
Error TextLayoutEngine::fit(const Page& page, Layout& result,int start) {
    if (page.count<1 || page.count>app::maxLines) return Error::InvalidPage;
    for (unsigned i=0;i<page.count;++i) if (page.lines[i].color!=app::blue && page.lines[i].color!=app::red) return Error::InvalidPage;
    LineLayout first{};
    for (int s=start;s>=1;--s) {
        Layout candidate{}; candidate.baseSize=s; int height=0; bool fits=true;
        for (unsigned i=0;i<page.count;++i) {
            auto& line=candidate.lines[i];
            line.size=page.smallFirstLine && page.count>1 && i==0 ? std::max(1,(s*4+5)/10) : s;
            Error err=Error::Ok;
            if(i==0 && first.size==line.size) line.bounds=first.bounds;
            else {
                err=font_.measure(page.lines[i].text,line.size,line.bounds);
                if(i==0 && err==Error::Ok) first=line;
            }
            if (err==Error::EmptyInk) { fits=false; break; }
            if (err!=Error::Ok) return err;
            if (line.bounds.width()>app::width-2*app::margin) { fits=false; break; }
            height+=line.bounds.height();
        }
        height+=(page.count-1)*app::gap;
        if (!fits || height>app::height-2*app::margin) continue;
        int y=(app::height-height)/2;
        for (unsigned i=0;i<page.count;++i) {
            auto& line=candidate.lines[i]; line.x=(app::width-line.bounds.width())/2-line.bounds.left;
            line.baseline=y-line.bounds.top; y+=line.bounds.height()+app::gap;
        }
        result=candidate; return Error::Ok;
    }
    return Error::NoFit;
}
Error TextLayoutEngine::render(const Page& page,const Layout& layout,uint16_t* frame,size_t pixels) {
    if (!frame || pixels<app::framePixels) return Error::Buffer;
    if (page.count<1 || page.count>app::maxLines) return Error::InvalidPage;
    std::fill_n(frame,app::framePixels,0xffff);
    for (unsigned i=0;i<page.count;++i) { auto e=font_.rasterize(page.lines[i],layout.lines[i],frame,pixels); if(e!=Error::Ok) return e; }
    return Error::Ok;
}
