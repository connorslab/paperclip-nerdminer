#include "displayDriver.h"

#ifdef T_QT_DISPLAY
#include <TFT_eSPI.h>
#include "paperclipPanel.h"
#include "paperclipScreens.h"
#include "rotation.h"

static TFT_eSPI tft;

void t_qtDisplay_Init(void)
{
  tft.init();
  tft.setRotation(LANDSCAPE);
  tft.setSwapBytes(true);
}

void t_qtDisplay_AlternateScreenState(void)
{
  int screen_state = digitalRead(TFT_BL);
  Serial.println("Switching display state");
  digitalWrite(TFT_BL, !screen_state);
}

void t_qtDisplay_AlternateRotation(void)
{
  tft.setRotation( rotationRight(tft.getRotation()) );
}

static void present(paperclip::Page page, const paperclip::Values &values) {
    paperclip::presentTft<128>(tft, 128, page, values);
}

using Screens = paperclip::Screens<present>;
DisplayDriver t_qtDisplayDriver = Screens::driver(
    t_qtDisplay_Init, t_qtDisplay_AlternateScreenState, t_qtDisplay_AlternateRotation,
    Screens::idleFrame, 128, 128);
#endif
