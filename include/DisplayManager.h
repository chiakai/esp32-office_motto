#pragma once
#include "HardwareConfig.h"
#include "Types.h"
#include <TFT_eSPI.h>
class DisplayManager {
public:
    ~DisplayManager();
    bool init();
    bool setRotation(unsigned degrees);
    void present();
    uint16_t* frame() { return frame_; }
private:
    TFT_eSPI lcd_;
    uint16_t* frame_ = nullptr;
};
