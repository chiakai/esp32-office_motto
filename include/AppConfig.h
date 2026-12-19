#pragma once
#include <cstddef>
#include <cstdint>
#include <initializer_list>
namespace app {
constexpr int width = 320, height = 170, margin = 4, gap = 2;
constexpr unsigned helpSize=27;
constexpr int maxSize = 162, singleSmallMax = 50;
constexpr size_t maxLineBytes = 256, maxLines = 3, maxPages = 50;
constexpr size_t framePixels = width * height, frameBytes = framePixels * sizeof(uint16_t);
constexpr size_t glyphCacheBudget = 512 * 1024;
constexpr char fontPath[] = "/fonts/OfficeMottoCJK-Bold.ttf";
constexpr uint32_t blue = 0x063f98, red = 0x810d24;
constexpr uint16_t rgb565(uint32_t rgb) {
    return ((rgb >> 19) & 31) << 11 | ((rgb >> 10) & 63) << 5 | ((rgb >> 3) & 31);
}
inline uint16_t blend(uint32_t rgb, unsigned alpha) {
    uint32_t out = 0;
    for (int shift : {16, 8, 0}) {
        unsigned c = (rgb >> shift) & 255;
        out |= ((c * alpha + 255 * (255 - alpha) + 127) / 255) << shift;
    }
    return rgb565(out);
}
}
