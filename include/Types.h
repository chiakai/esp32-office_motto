#pragma once
#include "AppConfig.h"
#include <array>
struct Line { const char* text = nullptr; uint32_t color = app::blue; unsigned split=0; uint32_t second=app::blue; };
struct Page { std::array<Line, app::maxLines> lines{}; unsigned count = 0; bool smallFirstLine = false; };
struct StartupScreen {
    static constexpr uint32_t durationMs=3000,whiteMs=1000;
    static bool whiteElapsed(uint32_t start,uint32_t now) { return now-start>=whiteMs; }
    static bool elapsed(uint32_t start,uint32_t now) { return now-start>=durationMs; }
    static Page page() {
        Page p;
        p.count=2;
        p.lines[0]={"Office Motto",app::blue,7,app::red};
        p.lines[1]={"工作真言",app::red,2,app::blue};
        return p;
    }
};
struct Bounds { int left=0, top=0, right=0, bottom=0; int width() const { return right-left; } int height() const { return bottom-top; } };
struct LineLayout { Bounds bounds; int x=0, baseline=0; unsigned size=0,widthPx=0; };
struct Layout { std::array<LineLayout, app::maxLines> lines{}; unsigned baseSize=0; };
enum class Error { Ok, InvalidText, MissingGlyph, EmptyInk, Font, NoFit, InvalidPage, Buffer };
