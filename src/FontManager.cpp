#include "FontManager.h"
#include <algorithm>
#include <cstring>
#ifdef ARDUINO
#include <LittleFS.h>
#include <esp_heap_caps.h>
#endif
FontManager::~FontManager() { close(); }
void FontManager::close() {
    if (face_) FT_Done_Face(face_);
    face_ = nullptr;
    if (library_) FT_Done_FreeType(library_);
    library_ = nullptr;
#ifdef ARDUINO
    file_.close();
#else
    if (file_) fclose(file_);
    file_ = nullptr;
#endif
    stream_ = {};
    free(cache_);
    free(masks_);
    masks_=nullptr;
    std::fill_n(entries_,slots,Entry{});
    hits_=evictions_=0;
    clock_=0;
    cache_=nullptr;
    std::fill_n(tags_,blockCount,0UL);
    next_=0;
}
bool FontManager::readBlock(unsigned long offset, unsigned char* dest, unsigned long size) {
#ifdef ARDUINO
    return file_.seek(offset,SeekSet) && file_.read(dest,size)==size;
#else
    return !fseek(file_,static_cast<long>(offset),SEEK_SET) && fread(dest,1,size,file_)==size;
#endif
}
unsigned long FontManager::read(FT_Stream stream, unsigned long offset, unsigned char* buffer, unsigned long count) {
    auto* self = static_cast<FontManager*>(stream->descriptor.pointer);
    if (offset > stream->size || count > stream->size-offset) return count ? 0 : 1;
    // A zero-length request only checks whether the seek is valid.
    unsigned long done=0;
    while(done<count) {
        const auto base=offset-offset%blockSize;
        unsigned slot=0;
        while(slot<blockCount && self->tags_[slot]!=base+1) ++slot;
        if(slot==blockCount) {
            slot=self->next_++%blockCount;
            self->tags_[slot]=0;
            auto length=std::min<unsigned long>(blockSize,stream->size-base);
            if(!self->readBlock(base,self->cache_+slot*blockSize,length)) return done;
            self->tags_[slot]=base+1;
        }
        auto n=std::min<unsigned long>(count-done,blockSize-(offset-base));
        memcpy(buffer+done,self->cache_+slot*blockSize+(offset-base),n);
        done+=n;
        offset+=n;
    }
    return done;
}
bool FontManager::open(const char* path) {
    close();
#ifdef ARDUINO
    file_ = LittleFS.open(path, "r");
    if (!file_ || file_.isDirectory()) { close(); return false; }
    stream_.size = file_.size();
#else
    file_ = fopen(path, "rb");
    if (!file_) return false;
    if (fseek(file_, 0, SEEK_END) || ftell(file_) <= 0) { close(); return false; }
    stream_.size = static_cast<unsigned long>(ftell(file_));
#endif
#ifdef ARDUINO
    cache_=static_cast<unsigned char*>(heap_caps_malloc(blockSize*blockCount,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    masks_=static_cast<unsigned char*>(heap_caps_malloc(slots*stride,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
#else
    cache_=static_cast<unsigned char*>(malloc(blockSize*blockCount));
    masks_=static_cast<unsigned char*>(malloc(slots*stride));
#endif
    if(!cache_ || !masks_) { close(); return false; }
    stream_.descriptor.pointer = this;
    stream_.read = read;
    FT_Open_Args args{}; args.flags = FT_OPEN_STREAM; args.stream = &stream_;
    if (FT_Init_FreeType(&library_) || FT_Open_Face(library_, &args, 0, &face_) || FT_Select_Charmap(face_, FT_ENCODING_UNICODE)) {
        close(); return false;
    }
    return true;
}
Error FontManager::decode(const char* text, std::array<uint32_t, app::maxLineBytes>& out, size_t& count) {
    count = 0;
    if (!text) return Error::InvalidText;
    size_t len = 0;
    while (len <= app::maxLineBytes && text[len]) ++len;
    if (!len || len > app::maxLineBytes) return Error::InvalidText;
    for (size_t i=0; i<len;) {
        unsigned c = static_cast<unsigned char>(text[i++]), n=0, min=0;
        uint32_t cp = c;
        if (c >= 0xc2 && c <= 0xdf) { n=1; cp=c&31; min=0x80; }
        else if (c >= 0xe0 && c <= 0xef) { n=2; cp=c&15; min=0x800; }
        else if (c >= 0xf0 && c <= 0xf4) { n=3; cp=c&7; min=0x10000; }
        else if (c >= 0x80) return Error::InvalidText;
        if (i+n > len) return Error::InvalidText;
        while (n--) { unsigned b=static_cast<unsigned char>(text[i++]); if ((b&0xc0)!=0x80) return Error::InvalidText; cp=(cp<<6)|(b&63); }
        if (cp<min || cp>0x10ffff || (cp>=0xd800 && cp<=0xdfff) || cp<0x20 || (cp>=0x7f && cp<=0x9f)) return Error::InvalidText;
        out[count++] = cp;
    }
    return Error::Ok;
}
Error FontManager::walk(const char* text, unsigned size, Bounds& bounds, uint16_t* frame, int x, int baseline, uint32_t color,unsigned widthPx,unsigned split,uint32_t second) {
    std::array<uint32_t, app::maxLineBytes> cps{}; size_t count;
    auto err=decode(text,cps,count); if (err!=Error::Ok) return err;
    if (!face_ || !size || size>app::maxSize || widthPx>app::maxSize || FT_Set_Pixel_Sizes(face_,widthPx,size)) return Error::Font;
    int pen=0; FT_UInt previous=0; bool ink=false;
    bounds={};
    for (size_t i=0;i<count;++i) {
        FT_UInt glyph=FT_Get_Char_Index(face_,cps[i]); if (!glyph) return Error::MissingGlyph;
        if (previous && FT_HAS_KERNING(face_)) { FT_Vector k{}; if (FT_Get_Kerning(face_,previous,glyph,FT_KERNING_DEFAULT,&k)) return Error::Font; pen+=k.x/64; }
        constexpr FT_Int32 flags=FT_LOAD_TARGET_NORMAL;
        Entry current{};
        if(frame) {
            for(auto& e:entries_) {
                if(e.face==face_ && e.glyph==glyph && e.size==size && e.widthPx==widthPx && e.flags==flags) {
                    e.used=++clock_;
                    current=e;
                    ++hits_;
                    break;
                }
            }
        }
        if(!current.face) {
            if(FT_Load_Glyph(face_,glyph,flags)) return Error::Font;
            auto slot=face_->glyph;
            if(frame && FT_Render_Glyph(slot,FT_RENDER_MODE_NORMAL)) return Error::Font;
            current={face_,glyph,size,widthPx,flags,++clock_,slot->bitmap_left,slot->bitmap_top,
                     int(slot->advance.x/64),slot->bitmap};
            auto& bitmap=current.bitmap;
            // Oversized and negative-pitch bitmaps use the live slot for this draw.
            if(frame && bitmap.rows && bitmap.pitch>0 && bitmap.rows<=stride/bitmap.pitch) {
                auto victim=std::min_element(entries_,entries_+slots,
                    [](const Entry& a,const Entry& b){return a.used<b.used;});
                if(victim->face) ++evictions_;
                auto dest=masks_+(victim-entries_)*stride;
                memcpy(dest,bitmap.buffer,bitmap.rows*bitmap.pitch);
                bitmap.buffer=dest;
                *victim=current;
            }
        }
        const auto& b=current.bitmap;
        if (b.width && b.rows) {
            if (frame && (b.pixel_mode!=FT_PIXEL_MODE_GRAY || b.num_grays!=256)) return Error::Font;
            Bounds g{pen+current.left,-current.top,pen+current.left+int(b.width),-current.top+int(b.rows)};
            if (!ink) bounds=g;
            else { bounds.left=std::min(bounds.left,g.left); bounds.top=std::min(bounds.top,g.top); bounds.right=std::max(bounds.right,g.right); bounds.bottom=std::max(bounds.bottom,g.bottom); }
            ink=true;
            if (frame) for (unsigned row=0;row<b.rows;++row) for (unsigned col=0;col<b.width;++col) {
                int px=x+g.left+col, py=baseline+g.top+row;
                if (px<app::margin || px>=app::width-app::margin || py<app::margin || py>=app::height-app::margin) return Error::NoFit;
                const auto* data = b.buffer + (b.pitch>=0 ? row*b.pitch : (b.rows-1-row)*(-b.pitch));
                if (data[col]) frame[py*app::width+px]=app::blend(split && i>=split?second:color,data[col]);
            }
        }
        pen+=current.advance; previous=glyph;
    }
    return ink ? Error::Ok : Error::EmptyInk;
}
Error FontManager::measure(const char* text, unsigned size, Bounds& bounds,unsigned widthPx) { return walk(text,size,bounds,nullptr,0,0,0,widthPx); }
Error FontManager::rasterize(const Line& line,const LineLayout& layout,uint16_t* frame,size_t pixels) {
    if (!frame || pixels<app::framePixels) return Error::Buffer;
    Bounds b;
    auto error=walk(line.text,layout.size,b,frame,layout.x,layout.baseline,line.color,layout.widthPx,line.split,line.second);
    if(error!=Error::Ok) return error;
    const Bounds& expected=layout.bounds;
    return b.left==expected.left && b.right==expected.right &&
           b.top==expected.top && b.bottom==expected.bottom ? Error::Ok : Error::Font;
}
