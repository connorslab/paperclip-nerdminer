#include "displayDriver.h"

#ifdef ST7735S_DISPLAY
#include <TFT_eSPI.h>
#include "paperclipPanel.h"
#include "paperclipScreens.h"
#include "rotation.h"

static TFT_eSPI tft;

void sp_kcDisplay_Init(void)
{
  tft.init();
  tft.setRotation(PORTRAIT);
  tft.setSwapBytes(true);
}

void sp_kcDisplay_AlternateScreenState(void)
{
  //int screen_state = digitalRead(TFT_BL);
  Serial.println("Switching display state");
  //digitalWrite(TFT_BL, !screen_state);
}

void sp_kcDisplay_AlternateRotation(void)
{
  tft.setRotation( rotationRight(tft.getRotation()) );
}

static void present(paperclip::Page page, const paperclip::Values &values) {
    paperclip::presentTft<128>(tft, 128, page, values);
}

using Screens = paperclip::Screens<present>;
DisplayDriver sp_kcDisplayDriver = Screens::driver(
    sp_kcDisplay_Init, sp_kcDisplay_AlternateScreenState, sp_kcDisplay_AlternateRotation,
    Screens::idleFrame, 128, 128);
#endif
