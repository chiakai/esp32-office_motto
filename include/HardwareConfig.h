#pragma once
// Official Setup206: ST7789, 8-bit parallel. No touch controller.
#define USER_SETUP_LOADED
#define ST7789_DRIVER
#define INIT_SEQUENCE_3
#define CGRAM_OFFSET
#define TFT_RGB_ORDER TFT_RGB
#define TFT_INVERSION_ON
#define TFT_PARALLEL_8_BIT
#define TFT_WIDTH 170
#define TFT_HEIGHT 320
#define TFT_CS 6
#define TFT_DC 7
#define TFT_RST 5
#define TFT_WR 8
#define TFT_RD 9
#define TFT_D0 39
#define TFT_D1 40
#define TFT_D2 41
#define TFT_D3 42
#define TFT_D4 45
#define TFT_D5 46
#define TFT_D6 47
#define TFT_D7 48
#define TFT_BL 38
#define TFT_BACKLIGHT_ON 1
#ifdef __cplusplus
namespace hw {
constexpr int button1 = 14, button2 = 0, power = 15;
constexpr int backlight = TFT_BL, pwmChannel = 0, pwmHz = 5000, pwmBits = 8;
// Index 3 was upside down with the physical buttons on the right.
constexpr int rotation0 = 1, rotation180 = 3;
constexpr unsigned flashBytes = 16u * 1024 * 1024, psramBytes = 8u * 1024 * 1024;
}
#endif
