#pragma once

#include <cstdint>
#include <cstdio>
#include <string>

using String = std::string;

constexpr int OUTPUT = 1, HIGH = 1, LOW = 0;
inline bool pinLevels[64]{};
inline void pinMode(int, int) {}
inline void digitalWrite(int pin, int level) { pinLevels[pin] = level; }
inline int digitalRead(int pin) { return pinLevels[pin]; }

#ifdef ESP32_2432S028R
inline int backlightDuty = 0;
inline void ledcSetup(int, int, int) {}
inline void ledcAttachPin(int, int) {}
inline void ledcWrite(int, int duty) { backlightDuty = duty; }
inline int ledcRead(int) { return backlightDuty; }
inline void delay(unsigned long) {}
inline unsigned long millis() { return 1000; }
#endif

struct HostSerial {
    void println(const char *line) { std::puts(line); }
};
inline HostSerial Serial;
