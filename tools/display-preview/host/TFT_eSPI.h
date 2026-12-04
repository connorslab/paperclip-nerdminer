#pragma once

#include "Arduino.h"
#ifdef ESP32_2432S028R
#include "TFT_Drivers/ILI9341_Defines.h"
#else
#include "User_Setups/Setup206_LilyGo_T_Display_S3.h"
#endif

// The firmware driver owns an instance. The host captures its final panel transfers.
class TFT_eSPI {
public:
    void init() {}
    void invertDisplay(bool enabled) { inverted = enabled; }
    void writecommand(uint8_t) {}
    void writedata(uint8_t) {}
    void setRotation(int value) { rotation = value; }
    int getRotation() const { return rotation; }
    void setSwapBytes(bool enabled) { swapBytes = enabled; }
    void pushImage(int x, int y, int w, int h, const uint16_t *source);

private:
    int rotation = 0;
    bool swapBytes = false;
    bool inverted = false;
};

void savePanelRgb(const char *filename);
