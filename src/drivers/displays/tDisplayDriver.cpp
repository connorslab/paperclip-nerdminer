#include "displayDriver.h"

#ifdef T_DISPLAY
#include <TFT_eSPI.h>
#include "paperclipPanel.h"
#include "paperclipScreens.h"
#include "rotation.h"

static TFT_eSPI tft;

void tDisplay_Init(void)
{
      //Init pin 15 to eneble 5V external power (LilyGo bug)
#ifdef PIN_ENABLE5V
    pinMode(PIN_ENABLE5V, OUTPUT);
    digitalWrite(PIN_ENABLE5V, HIGH);
#endif

  tft.init();
  #ifdef LILYGO_S3_T_EMBED
  tft.setRotation(ROTATION_270);
  #else
  tft.setRotation(ROTATION_90);
  #endif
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
    paperclip::presentTft<320>(tft, 170, page, values);
}

using Screens = paperclip::Screens<present>;
DisplayDriver tDisplayDriver = Screens::driver(
    tDisplay_Init, tDisplay_AlternateScreenState, tDisplay_AlternateRotation,
    Screens::idleFrame, 320, 170);
#endif
