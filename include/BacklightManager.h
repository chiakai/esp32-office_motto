#pragma once
#include "HardwareConfig.h"
#include <Arduino.h>
class BacklightManager {
public:
    bool init() {
        if(ledcSetup(hw::pwmChannel,hw::pwmHz,hw::pwmBits)==0) return false;
        ledcAttachPin(hw::backlight,hw::pwmChannel); ledcWrite(hw::pwmChannel,0); return true;
    }
    bool setLevel(unsigned percent) {
        if(percent!=30 && percent!=60 && percent!=90 && percent!=100) return false;
        level_=percent; ledcWrite(hw::pwmChannel,(percent*255+50)/100); return true;
    }
    void cycle() { setLevel(level_==30 ? 60 : level_==60 ? 90 : level_==90 ? 100 : 30); }
private:
    unsigned level_=100;
};
