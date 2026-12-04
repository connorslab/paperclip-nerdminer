#include "displayDriver.h"

#ifdef M5STICKCPLUS_DISPLAY
#include <M5StickCPlus.h>
#include "paperclipPanel.h"
#include "paperclipScreens.h"
#include "rotation.h"

static int screen_state = 1;

void m5stickCPlusDriver_Init(void)
{
  M5.begin();
  M5.Lcd.setRotation(LANDSCAPE);
  M5.Lcd.setSwapBytes(true);
  M5.Axp.ScreenBreath(100);
}

void m5stickCPlusDriver_AlternateScreenState(void)
{
  if (screen_state==1) {
    M5.Lcd.writecommand(ST7789_DISPOFF);
    M5.Axp.ScreenBreath(0);
    screen_state=0;
  } else {
    M5.Lcd.writecommand(ST7789_DISPON);
    M5.Axp.ScreenBreath(100);
    screen_state=1;
  }
}

void m5stickCPlusDriver_AlternateRotation(void)
{
    M5.Lcd.setRotation( flipRotation(M5.Lcd.getRotation()) );
}

static void present(paperclip::Page page, const paperclip::Values &values) {
    paperclip::presentTft<240>(M5.Lcd, 135, page, values);
}

using Screens = paperclip::Screens<present>;
DisplayDriver m5stickCPlusDriver = Screens::driver(
    m5stickCPlusDriver_Init, m5stickCPlusDriver_AlternateScreenState, m5stickCPlusDriver_AlternateRotation,
    Screens::idleFrame, 240, 135);
#endif
