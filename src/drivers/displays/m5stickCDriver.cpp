#include "displayDriver.h"

#ifdef M5STICKC_DISPLAY
#include <M5StickC.h>
#include "paperclipPanel.h"
#include "paperclipScreens.h"
#include "rotation.h"

static int screen_state = 1;

void m5stickCDriver_Init(void)
{
  M5.begin();
  M5.Lcd.setRotation(LANDSCAPE);
  M5.Lcd.setSwapBytes(true);
  M5.Axp.ScreenBreath(10);
}

void m5stickCDriver_AlternateScreenState(void)
{
  if (screen_state==1) {
    M5.Lcd.writecommand(ST7735_DISPOFF);
    M5.Axp.ScreenBreath(0);
    screen_state=0;
  } else {
    M5.Lcd.writecommand(ST7735_DISPON);
    M5.Axp.ScreenBreath(10);
    screen_state=1;
  }
}

void m5stickCDriver_AlternateRotation(void)
{
    M5.Lcd.setRotation( flipRotation(M5.Lcd.getRotation()) );
}

static void present(paperclip::Page page, const paperclip::Values &values) {
    paperclip::presentTft<160>(M5.Lcd, 80, page, values);
}

using Screens = paperclip::Screens<present>;
DisplayDriver m5stickCDriver = Screens::driver(
    m5stickCDriver_Init, m5stickCDriver_AlternateScreenState, m5stickCDriver_AlternateRotation,
    Screens::idleFrame, 160, 80);
#endif
