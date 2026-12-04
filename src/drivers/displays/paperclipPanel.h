#pragma once

#include "paperclipUi.h"
#include <algorithm>

namespace paperclip {

// Eight scanlines fit the classic ESP32's internal RAM while Wi-Fi is active.
// Compose a complete band before transferring it, so live text never flashes blank.
template<int Width>
class PanelBand {
    static constexpr int rows = 8;
    uint16_t pixels[Width * rows];
    int top;
public:
    void fillRect(int x, int y, int w, int h, uint16_t color) {
        const int endY = smaller(y + h, top + rows);
        const int endX = smaller(x + w, Width);
        if (x < 0) x = 0;
        if (y < top) y = top;
        if (x >= endX) return;
        for (; y < endY; ++y) {
            std::fill_n(pixels + (y - top) * Width + x, endX - x, color);
        }
    }

    template<class Transfer>
    void present(int height, Page page, const Values &v, Transfer transfer) {
        for (top = 0; top < height; top += rows) {
            draw(*this, Width, height, page, v);
            transfer(top, smaller(rows, height - top), pixels);
        }
    }
};

template<int Width, class TFT>
void presentTft(TFT &tft, int height, Page page, const Values &v) {
    static PanelBand<Width> band;
    band.present(height, page, v, [&](int y, int rows, uint16_t *pixels) {
        tft.pushImage(0, y, Width, rows, pixels);
    });
}

} // namespace paperclip
