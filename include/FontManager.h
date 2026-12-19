#pragma once
#include "Types.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#ifdef ARDUINO
#include <FS.h>
#else
#include <cstdio>
#endif
// Single-owner, non-copyable; face destroyed before its file/stream.
class FontManager {
public:
    FontManager() = default;
    ~FontManager();
    FontManager(const FontManager&) = delete;
    FontManager& operator=(const FontManager&) = delete;
    bool open(const char* path);
    void close();
    unsigned hits() const { return hits_; }
    unsigned evictions() const { return evictions_; }
    Error measure(const char* text, unsigned size, Bounds& bounds,unsigned widthPx=0);
    Error rasterize(const Line& line, const LineLayout& layout, uint16_t* frame, size_t pixels);
    static Error decode(const char* text, std::array<uint32_t, app::maxLineBytes>& out, size_t& count);
private:
    // One face per open(), one rendering mode. Store coverage, never RGB.
    struct Entry {
        FT_Face face;
        FT_UInt glyph;
        unsigned size,widthPx;
        FT_Int32 flags;
        uint64_t used;
        int left,top,advance;
        FT_Bitmap bitmap;
    };
    static constexpr unsigned slots=32, stride=15*1024;
    static_assert(slots*(sizeof(Entry)+stride)<=app::glyphCacheBudget);
    Entry entries_[slots]{};
    unsigned char* masks_=nullptr;
    uint64_t clock_=0;
    unsigned hits_=0, evictions_=0;
    static constexpr unsigned blockSize=2048, blockCount=64;
    unsigned char* cache_=nullptr;
    unsigned long tags_[blockCount]{};
    unsigned next_=0;
    bool readBlock(unsigned long offset, unsigned char* dest, unsigned long size);
    FT_Library library_ = nullptr;
    FT_Face face_ = nullptr;
    FT_StreamRec stream_{};
#ifdef ARDUINO
    fs::File file_;
#else
    FILE* file_ = nullptr;
#endif
    static unsigned long read(FT_Stream stream, unsigned long offset, unsigned char* buffer, unsigned long count);
    Error walk(const char* text, unsigned size, Bounds& bounds, uint16_t* frame, int x, int baseline, uint32_t color,unsigned widthPx,unsigned split=0,uint32_t second=0);
};
