#pragma once

#include <cstdint>

// The preview advances pages through the firmware dispatcher, with no touch input.
constexpr int HSPI = 1;
struct SPIClass {
    explicit SPIClass(int) {}
    void begin(int, int, int, int) {}
};

struct TFT_eTouchBase {
    struct Calibation { int x0, x1, y0, y1, rotation; };
};

template<class Display>
struct TFT_eTouch : TFT_eTouchBase {
    TFT_eTouch(Display &, int, int, SPIClass &) {}
    void init() {}
    void setCalibration(const Calibation &) {}
    bool getXY(int16_t &, int16_t &) { return false; }
};
