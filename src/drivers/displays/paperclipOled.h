#pragma once

#include <U8g2lib.h>
#include "../../media/paperclipMark.h"
#include "drivers/storage/storage.h"
#include "monitor.h"
#include "version.h"

namespace paperclip {

inline void oledMark(U8G2 &oled, int x, int y) {
    constexpr int size = 24;
    const uint8_t *mask = monoMark24;
    for (int row = 0; row < size; ++row)
        for (int col = 0; col < size; ++col)
            if (mask[(row * size + col)/8] & (0x80 >> (col%8)))
                oled.drawPixel(x + col, y + row);
}

inline void oledBoot(U8G2 &oled, bool small) {
    oled.clearBuffer();
    oledMark(oled, 0, 0);
    oled.setFont(u8g2_font_5x7_tf);
    oled.drawStr(small ? 26 : 30, 10, "Paperclip");
    oled.drawStr(small ? 26 : 0, small ? 21 : 40, "XBT MINER");
    oled.drawStr(0, small ? 39 : 57, CURRENT_VERSION);
    oled.sendBuffer();
}

inline void oledSetup(U8G2 &oled, bool small) {
    oled.clearBuffer();
    oled.setFont(u8g2_font_5x7_tf);
    oled.drawStr(0, 8, small ? "XBT SETUP" : "XBT WI-FI SETUP");
    oled.drawStr(0, small ? 18 : 26, DEFAULT_SSID);
    oled.drawStr(0, small ? 29 : 43, "Password");
    oled.drawStr(0, small ? 39 : 56, DEFAULT_WIFIPW);
    oled.sendBuffer();
}

inline void oledPrice(U8G2 &oled, unsigned long elapsed, bool small) {
    const clock_data data = getClockData(elapsed);
    oled.clearBuffer();
    oled.setFont(u8g2_font_5x7_tf);
    oled.drawStr(0, 8, "XBT / USD");
    oled.setFont(u8g2_font_helvB12_tf);
    if (oled.getStrWidth(data.btcPrice.c_str()) > oled.getDisplayWidth())
        oled.setFont(u8g2_font_5x7_tf);
    oled.drawStr(0, small ? 27 : 36, data.btcPrice.c_str());
    oled.setFont(u8g2_font_5x7_tf);
    oled.drawStr(0, small ? 39 : 56, ("Tip " + data.blockHeight).c_str());
    oled.sendBuffer();
}
} // namespace paperclip
