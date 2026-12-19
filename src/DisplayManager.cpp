#include "DisplayManager.h"
#include <esp_heap_caps.h>
#include <algorithm>
DisplayManager::~DisplayManager() { if(frame_) heap_caps_free(frame_); }
bool DisplayManager::init() {
    pinMode(hw::power,OUTPUT); digitalWrite(hw::power,HIGH);
    pinMode(hw::backlight,OUTPUT); digitalWrite(hw::backlight,LOW);
    frame_=static_cast<uint16_t*>(heap_caps_malloc(app::frameBytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!frame_) return false;
    lcd_.init();
    digitalWrite(hw::backlight,LOW);
#if POC_LCD_NEW_MODULE
    // Official example's LCD_MODULE_CMD_1 table (upstream MIT license in docs/upstream).
    struct Command { uint8_t cmd,len; uint8_t data[14]; };
    static const Command commands[]={
        {0x11,0,{0}},{0x3a,1,{0x05}},{0xb2,5,{0x0b,0x0b,0,0x33,0x33}},
        {0xb7,1,{0x75}},{0xbb,1,{0x28}},{0xc0,1,{0x2c}},{0xc2,1,{1}},
        {0xc3,1,{0x1f}},{0xc6,1,{0x13}},{0xd0,1,{0xa7}},{0xd0,2,{0xa4,0xa1}},
        {0xd6,1,{0xa1}},{0xe0,14,{0xf0,5,0x0a,6,6,3,0x2b,0x32,0x43,0x36,0x11,0x10,0x2b,0x32}},
        {0xe1,14,{0xf0,8,0x0c,0x0b,9,0x24,0x2b,0x22,0x43,0x38,0x15,0x16,0x2f,0x37}}
    };
    for(const auto& c:commands) {
        lcd_.writecommand(c.cmd); for(unsigned i=0;i<c.len;++i) lcd_.writedata(c.data[i]);
        if(c.cmd==0x11) delay(120); // Datasheet sleep-out wait, initialization only.
    }
#endif
    lcd_.setSwapBytes(true);
    std::fill_n(frame_,app::framePixels,0xffff);
    return setRotation(0);
}
bool DisplayManager::setRotation(unsigned degrees) {
    if(degrees!=0 && degrees!=180) return false;
    lcd_.setRotation(degrees==0 ? hw::rotation0 : hw::rotation180);
    return lcd_.width()==app::width && lcd_.height()==app::height;
}
void DisplayManager::present() { if(frame_) lcd_.pushImage(0,0,app::width,app::height,frame_); }
