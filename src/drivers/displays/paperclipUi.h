#pragma once

#include <stdint.h>
#include <string.h>
#include "../../media/paperclipMark.h"
#include "../../media/paperclipAscii.h"

// All rendering is in logical RGB565, including text and the Paperclip mark.
// A display or host framebuffer supplies fillRect(x, y, width, height, color).
namespace paperclip {

enum class Page { Boot, Setup, Mining, Clock, Network, Work, Price, Fees };

struct Values {
    const char *version = "", *ssid = "", *password = "";
    const char *rate = "", *shares = "", *best = "", *templates = "";
    const char *megahashes = "", *uptime = "", *time = "", *temperature = "";
    const char *price = "", *height = "";
    const char *miningPrice = nullptr; // CYD mining header; "--" when the cache is stale.
    const char *networkRate = "", *difficulty = "", *fee = "", *remaining = "";
    const char *fastFee = "", *hourFee = "", *economyFee = "", *minimumFee = "";
};

constexpr uint16_t rgb(unsigned r, unsigned g, unsigned b) {
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}
constexpr uint16_t navy = rgb(12, 24, 43), panel = rgb(22, 40, 63);
constexpr uint16_t ink = rgb(248, 248, 245), muted = rgb(176, 198, 217);
constexpr uint16_t orange = rgb(245, 104, 53), rule = rgb(56, 78, 98);

// Use the firmware's vendored font bitmaps on both host and ESP32.
namespace type {
#ifndef PROGMEM
#define PAPERCLIP_NATIVE_PROGMEM
#define PROGMEM
#endif
struct GFXglyph {
    uint16_t bitmapOffset;
    uint8_t width, height, xAdvance;
    int8_t xOffset, yOffset;
};
struct GFXfont {
    const uint8_t *bitmap;
    const GFXglyph *glyph;
    uint16_t first, last;
    uint8_t yAdvance;
};
#include "../../../lib/TFT_eSPI/Fonts/GFXFF/FreeSansBold9pt7b.h"
#include "../../../lib/TFT_eSPI/Fonts/GFXFF/FreeSansBold18pt7b.h"
#include "../../../lib/TFT_eSPI/Fonts/GFXFF/FreeSans9pt7b.h"
#include "../../../lib/TFT_eSPI/Fonts/GFXFF/FreeSansBold12pt7b.h"
#include "../../../lib/TFT_eSPI/Fonts/GFXFF/FreeSansBold24pt7b.h"
#ifdef PAPERCLIP_NATIVE_PROGMEM
#undef PROGMEM
#undef PAPERCLIP_NATIVE_PROGMEM
#endif
} // namespace type

inline int smaller(int a, int b) { return a < b ? a : b; }
inline const char *value(const char *s) { return s && *s ? s : "--"; }

template<class Canvas>
void mark(Canvas &c, int x, int y, int size) {
    const uint8_t *coverage = mark48;
    switch (size) {
        case 20: coverage = mark20; break;
        case 24: coverage = mark24; break;
        case 28: coverage = mark28; break;
        case 32: coverage = mark32; break;
        case 36: coverage = mark36; break;
        case 40: coverage = mark40; break;
    }
    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            uint8_t pair = coverage[(row * size + col) / 2];
            uint8_t level = col % 2 ? pair & 15 : pair >> 4;
            if (level) c.fillRect(x + col, y + row, 1, 1, markColors[level]);
        }
    }
}

// Upper-left origin. Limit each label to its column.
template<class Canvas>
void label(Canvas &c, int x, int y, int width, const char *s, uint16_t color, int scale = 1) {
    for (; *s && width >= 5 * scale; ++s, x += 6 * scale, width -= 6 * scale) {
        unsigned ch = static_cast<unsigned char>(*s);
        if (ch < 32 || ch > 126) ch = '?';
        for (int col = 0; col < 5; ++col) {
            uint8_t bits = asciiColumns[ch - 32][col];
            for (int row = 0; bits; ++row, bits >>= 1) {
                if (bits & 1) c.fillRect(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

inline const type::GFXglyph &glyph(const type::GFXfont &f, char ch) {
    unsigned code = static_cast<unsigned char>(ch);
    return f.glyph[(code >= f.first && code <= f.last ? code : '?') - f.first];
}

inline int textWidth(const type::GFXfont &f, const char *s) {
    int w = 0;
    while (*s) w += glyph(f, *s++).xAdvance;
    return w;
}

// Baseline origin. Shrink long values to the small face, then to the bitmap face.
template<class Canvas>
void text(Canvas &c, int x, int baseline, int width, const char *s, const type::GFXfont &face, uint16_t color = ink) {
    s = value(s);
    const type::GFXfont *f = &face;
    if (textWidth(*f, s) > width) f = &type::FreeSansBold9pt7b;
    if (textWidth(*f, s) > width) {
        label(c, x, baseline - 7, width, s, color);
        return;
    }
    for (; *s; ++s) {
        const auto &g = glyph(*f, *s);
        int bit = 0;
        for (int row = 0; row < g.height; ++row) {
            int start = 0;
            for (int col = 0; col <= g.width; ++col) {
                if (col < g.width) {
                    int i = bit++;
                    if (f->bitmap[g.bitmapOffset + i / 8] & (0x80 >> (i % 8))) continue;
                }
                if (col > start) c.fillRect(x + g.xOffset + start, baseline + g.yOffset + row, col - start, 1, color);
                start = col + 1;
            }
        }
        x += g.xAdvance;
    }
}

template<class Canvas>
void caption(Canvas &c, int x, int y, int width, const char *s, uint16_t color, bool tall) {
    if (tall && textWidth(type::FreeSans9pt7b, s) <= width)
        text(c, x, y + 13, width, s, type::FreeSans9pt7b, color);
    else label(c, x, y, width, s, color);
}

template<class Canvas>
void header(Canvas &c, int w, int top, int pad, const char *quote) {
    int size = top >= 56 ? 40 : top >= 44 ? 36 : top >= 38 ? 32 : top >= 32 ? 28 : 20;
    mark(c, pad, (top - size) / 2, size);
    if (w >= 200) text(c, pad + size + 9, top / 2 + (top >= 56 ? 8 : 6), w - size - 84, "Paperclip", top >= 56 ? type::FreeSansBold12pt7b : type::FreeSansBold9pt7b);
    else label(c, pad + size + 4, (top - 7) / 2, w - 66, "Paperclip", ink);
    if (quote) {
        const int right = w - pad;
        const int left = pad + size + 18 + textWidth(type::FreeSansBold12pt7b, "Paperclip");
        const char *price = value(quote);
        const type::GFXfont *face = &type::FreeSansBold12pt7b;
        if (textWidth(*face, price) > right - left) face = &type::FreeSansBold9pt7b;
        if (textWidth(*face, price) > right - left) price = "--";
        label(c, right - 41, 9, 41, "XBT/USD", muted);
        text(c, right - textWidth(*face, price), top - 12, right - left, price, *face);
    } else {
        int scale = w >= 240 && top >= 38 ? 2 : 1;
        int badge = 18 * scale + 10;
        c.fillRect(w - pad - badge, (top - (7*scale + 8))/2, badge, 7*scale + 8, orange);
        label(c, w - pad - badge + 5, (top - 7*scale)/2, badge - 8, "XBT", navy, scale);
    }
    c.fillRect(0, top, w, 1, rule);
}

template<class Canvas>
void metric(Canvas &c, int x, int y, int w, int h, const char *name, const char *s, bool tall = false) {
    const int p = w < 100 ? 4 : 8;
    c.fillRect(x, y, w, h, panel);
    caption(c, x + p, y + p, w - 2*p, name, muted, tall);
    if (h < 31) label(c, x + p, y + h - 10, w - 2*p, value(s), ink);
    else text(c, x + p, y + h - 6, w - 2*p, s, type::FreeSansBold9pt7b);
}

template<class Canvas>
void draw(Canvas &c, int w, int h, Page page, const Values &v) {
    const bool compact = h <= 88;
    const bool tall = h >= 200;
    const int pad = w < 200 ? 4 : 12;
    const int top = compact ? 24 : h >= 200 ? 60 : h >= 150 ? 46 : w >= 200 ? 38 : 34;
    c.fillRect(0, 0, w, h, navy);
    if (page == Page::Boot) {
        const int size = compact ? 24 : 48;
        const int left = w >= 210 ? (w - 192) / 2 : pad;
        const int mid = h / 2;
        mark(c, left, mid - size/2, size);
        const int x = left + size + 8;
        text(c, x, mid + 1, w - x - pad, "Paperclip", w >= 300 ? type::FreeSansBold18pt7b : type::FreeSansBold9pt7b);
        label(c, x, mid + 9, w - x - pad, "XBT MINER", orange);
        label(c, pad, h - 13, w - 2*pad, v.version, muted);
        return;
    }

    header(c, w, top, pad, page == Page::Mining ? v.miningPrice : nullptr);
    const int y = top + (compact ? 4 : 9);
    if (page == Page::Setup) {
        caption(c, pad, y, w - 2*pad, tall ? "Wi-Fi setup" : "WI-FI SETUP", orange, tall);
        if (compact) {
            label(c, pad, y + 10, w - 2*pad, "NETWORK", muted);
            label(c, pad, y + 20, w - 2*pad, value(v.ssid), ink);
            label(c, pad, y + 30, w - 2*pad, "PASSWORD", muted);
            label(c, pad, y + 40, w - 2*pad, value(v.password), ink);
            return;
        }
        int middle = y + (h >= 200 ? 72 : h >= 150 ? 53 : 39);
        caption(c, pad, middle - (tall ? 48 : h >= 150 && w >= 300 ? 36 : 24), w - 2*pad, tall ? "Join network" : "JOIN NETWORK", muted, tall);
        text(c, pad, middle - 1, w - 2*pad, v.ssid, h >= 150 && w >= 300 ? type::FreeSansBold18pt7b : type::FreeSansBold9pt7b);
        caption(c, pad, h - (tall ? 58 : 33), w - 2*pad, tall ? "Password" : "PASSWORD", muted, tall);
        text(c, pad, h - (tall ? 16 : 8), w - 2*pad, v.password, tall ? type::FreeSansBold12pt7b : type::FreeSansBold9pt7b);
        return;
    }

    const int gap = 3;
    const int cell = (w - 2*pad - gap)/2;
    if (page == Page::Network || page == Page::Fees) {
        const bool fees = page == Page::Fees;
        const int row = (h - y - pad - (fees || compact ? 0 : 12) - gap)/2;
        metric(c, pad, y, cell, row, fees ? "FAST / sat/vB" : "Network / EH/s", fees ? v.fastFee : v.networkRate, tall);
        metric(c, pad + cell + gap, y, cell, row, fees ? "1 HOUR / sat/vB" : "Difficulty", fees ? v.hourFee : v.difficulty, tall);
        metric(c, pad, y + row + gap, cell, row, fees ? "ECON / sat/vB" : "Block height", fees ? v.economyFee : v.height, tall);
        metric(c, pad + cell + gap, y + row + gap, cell, row, fees ? "MIN / sat/vB" : "30-min fee", fees ? v.minimumFee : v.fee, tall);
        if (!fees && !compact) {
            label(c, pad, h - 10, w - 2*pad, "HALVING", muted);
            label(c, pad + 50, h - 10, w - 2*pad - 50, value(v.remaining), ink);
        }
        return;
    }
    const int textArea = cell - (cell < 100 ? 8 : 16);
    const bool wideUptime = int(strlen(value(v.uptime))) * 6 - 1 > textArea;
    if (page == Page::Work && wideUptime) {
        const char *names[] = {"Jobs", "Total MH", "Accepted", "Uptime"};
        const char *values[] = {v.templates, v.megahashes, v.shares, v.uptime};
        const int row = (h - y - pad)/4;
        for (int i = 0; i < 4; ++i) {
            const char *s = value(values[i]);
            const int width = int(strlen(s)) * 6 - 1;
            const int base = y + row * i;
            if (row >= 18 && width + int(strlen(names[i])) * 6 + 6 > w - 2*pad) {
                label(c, pad, base, w - 2*pad, names[i], muted);
                label(c, pad, base + 9, w - 2*pad, s, ink);
            } else {
                label(c, pad, base + 2, w - 2*pad - width, names[i], muted);
                label(c, w - pad - width, base + 2, width, s, ink);
            }
        }
        return;
    }
    if (page == Page::Work) {
        const int row = (h - y - pad - gap)/2;
        metric(c, pad, y, cell, row, "Pool jobs", v.templates, tall);
        metric(c, pad + cell + gap, y, cell, row, "Total MH", v.megahashes, tall);
        metric(c, pad, y + row + gap, cell, row, (w < 200 ? "ACCEPTED" : "Accepted shares"), v.shares, tall);
        metric(c, pad + cell + gap, y + row + gap, cell, row, "Uptime", v.uptime, tall);
        return;
    }

    const bool clock = page == Page::Clock;
    const bool price = page == Page::Price;
    const char *title = clock ? "LOCAL TIME" : price ? "XBT PRICE / USD" : "HASHRATE / kH/s";
    const char *primary = clock ? v.time : price ? v.price : v.rate;
    if (price && (!primary || !*primary || strcmp(primary, "--") == 0)) primary = "Unavailable";
    const int foot = h - pad - (compact ? 23 : tall ? 55 : h >= 150 ? 43 : 34);
    caption(c, pad, y, w - 2*pad, title, orange, tall);
    int baseline = y + 9 + (foot - y - 9 + (compact ? 12 : 24))/2;
    text(c, pad, smaller(baseline, foot - 3), w - 2*pad, primary,
         tall ? type::FreeSansBold24pt7b : compact ? type::FreeSansBold9pt7b : type::FreeSansBold18pt7b);
    if (clock && wideUptime) {
        c.fillRect(pad, foot, w - 2*pad, h - pad - foot, panel);
        label(c, pad + 4, foot + 3, w - 2*pad - 8, "UPTIME", muted);
        const int tempX = w - pad - 45;
        label(c, tempX, foot + 3, 28, value(v.temperature), ink);
        label(c, w - pad - 12, foot + 3, 8, "C", muted);
        label(c, pad + 4, h - pad - 10, w - 2*pad - 8, value(v.uptime), ink);
        return;
    }
    const char *left = clock ? "Uptime (d h:m:s)" : price ? "Block height" : (w < 200 ? "ACCEPTED" : tall ? "Accepted" : "ACCEPTED SHARES");
    const char *right = clock ? "Chip temp / C" : price ? "Local time" : tall ? "Best difficulty" : "BEST DIFF";
    metric(c, pad, foot, cell, h - pad - foot, left, clock ? v.uptime : price ? v.height : v.shares, tall);
    metric(c, pad + cell + gap, foot, cell, h - pad - foot, right, clock ? v.temperature : price ? v.time : v.best, tall);
}
} // namespace paperclip
