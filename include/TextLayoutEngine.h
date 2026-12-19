#pragma once
#include "FontManager.h"
class TextLayoutEngine {
public:
    explicit TextLayoutEngine(FontManager& font):font_(font){}
    Error validate(const Page& page,Layout& result);
    Error startupLayout(Layout& result);
    Error layout(const Page& page, Layout& result);
    Error render(const Page& page, const Layout& layout, uint16_t* frame, size_t pixels);
private:
    Error fit(const Page& page,Layout& result,int start);
    FontManager& font_;
};
