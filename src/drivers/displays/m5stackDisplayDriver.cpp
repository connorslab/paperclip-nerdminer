#include "displayDriver.h"

#ifdef M5STACK_DISPLAY
#include <M5Stack.h>
#include "paperclipPanel.h"
#include "paperclipScreens.h"
#include "rotation.h"
#include "display.h"
#include <WiFi.h>

extern TSettings Settings;

void m5stackDisplay_Init(void)
{
  Serial.println("M5stack display driver initialized");
  M5.begin(); //Init M5Stack
  M5.Power.begin(); //Init power
  M5.Lcd.setSwapBytes(true);
}

void m5stackDisplay_AlternateScreenState(void)
{
}

void m5stackDisplay_AlternateRotation(void)
{
}

static void pollButtons(unsigned long) {
    M5.update();
    if (M5.BtnA.wasPressed()) switchToNextScreen();
}

static void present(paperclip::Page page, const paperclip::Values &values) {
    paperclip::presentTft<320>(M5.Lcd, page == paperclip::Page::Work ? 202 : 240, page, values);
    if (page == paperclip::Page::Work) {
        M5.Lcd.fillRect(0, 202, 320, 38, paperclip::navy);
        M5.Lcd.setTextSize(1);
        M5.Lcd.setTextColor(paperclip::muted, paperclip::navy);
        M5.Lcd.drawString("POOL  " + Settings.PoolAddress + ":" + String(Settings.PoolPort), 12, 204, 1);
        M5.Lcd.drawString("IP    " + WiFi.localIP().toString(), 12, 222, 1);
    }
}

using Screens = paperclip::Screens<present>;
DisplayDriver m5stackDisplayDriver = Screens::driver(
    m5stackDisplay_Init, m5stackDisplay_AlternateScreenState, m5stackDisplay_AlternateRotation,
    pollButtons, 320, 240);
#endif
