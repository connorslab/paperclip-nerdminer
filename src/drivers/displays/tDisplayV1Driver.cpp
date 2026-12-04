#include "displayDriver.h"

#ifdef V1_DISPLAY
#include <TFT_eSPI.h>
#include "paperclipPanel.h"
#include "paperclipScreens.h"
#include "rotation.h"

static TFT_eSPI tft;

void tDisplay_Init(void)
{
  tft.init();
  tft.setRotation(ROTATION_90);
  tft.setSwapBytes(true);
}

void tDisplay_AlternateScreenState(void)
{
  int screen_state = digitalRead(TFT_BL);
  Serial.println("Switching display state");
  digitalWrite(TFT_BL, !screen_state);
}

void tDisplay_AlternateRotation(void)
{
  tft.setRotation( flipRotation(tft.getRotation()) );
}

static void present(paperclip::Page page, const paperclip::Values &values) {
    paperclip::presentTft<240>(tft, 135, page, values);
}

using Screens = paperclip::Screens<present>;
DisplayDriver tDisplayV1Driver = Screens::driver(
    tDisplay_Init, tDisplay_AlternateScreenState, tDisplay_AlternateRotation,
    Screens::idleFrame, 240, 135);
#endif
