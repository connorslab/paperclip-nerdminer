#include <algorithm>
#include <array>
#include <bitset>
#include <fstream>
#include <stdexcept>
#include "TFT_eSPI.h"

namespace {
// The board setup describes the portrait panel. Rotation 1 selects landscape.
constexpr int width = TFT_HEIGHT, height = TFT_WIDTH;
std::array<uint16_t, width * height> framebuffer{};
std::bitset<width * height> written;
}

void TFT_eSPI::pushImage(int x, int y, int w, int h, const uint16_t *source) {
    if (rotation != 1) throw std::runtime_error("Capture requires landscape rotation 1");
    for (int row = std::max(0, y); row < std::min(height, y + h); ++row) {
        for (int col = std::max(0, x); col < std::min(width, x + w); ++col) {
            const uint16_t p = source[(row - y) * w + col - x];
            // setSwapBytes(true) makes a native RGB565 word arrive high byte first.
            const uint16_t rgb = swapBytes ? p : uint16_t((p >> 8) | (p << 8));
            const int offset = row * width + col;
            framebuffer[offset] = inverted ? uint16_t(~rgb) : rgb;
            written.set(offset);
        }
    }
}

void savePanelRgb(const char *filename) {
    if (!written.all()) throw std::runtime_error(std::string("Incomplete frame: ") + filename);
    written.reset();
    std::ofstream output;
    output.exceptions(std::ios::badbit | std::ios::failbit);
    output.open(filename, std::ios::binary);
    for (uint16_t pixel : framebuffer) {
        const unsigned red = pixel >> 11;
        const unsigned green = (pixel >> 5) & 0x3f;
        const unsigned blue = pixel & 0x1f;
        // Replicate high bits when expanding from the panel's 5/6-bit channels.
        const unsigned char rgb[] = {
            static_cast<unsigned char>((red << 3) | (red >> 2)),
            static_cast<unsigned char>((green << 2) | (green >> 4)),
            static_cast<unsigned char>((blue << 3) | (blue >> 2)),
        };
        output.write(reinterpret_cast<const char *>(rgb), sizeof(rgb));
    }
    output.close();
}
