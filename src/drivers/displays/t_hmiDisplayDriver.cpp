#include "displayDriver.h"

#ifdef T_HMI_DISPLAY
#include <TFT_eSPI.h>
#include "paperclipPanel.h"
#include "paperclipScreens.h"
#include "rotation.h"
#include "TouchHandler.h"
#include "display.h"

static TFT_eSPI tft;
TouchHandler touchHandler(tft, ETOUCH_CS, TOUCH_IRQ, SPI);

static void toggleFees() {
    static int previous = 0;
    const int fees = currentDisplayDriver->num_cyclic_screens - 1;
    int &page = currentDisplayDriver->current_cyclic_screen;
    if (page == fees) page = previous;
    else {
        previous = page;
        page = fees;
    }
}

void t_hmiDisplay_Init(void)
{
  pinMode(PWR_ON_PIN, OUTPUT);
  digitalWrite(PWR_ON_PIN, HIGH);

  delay(10);
  Serial.println(F("Turn on the main power"));

  pinMode(PWR_EN_PIN, OUTPUT);
  digitalWrite(PWR_EN_PIN, HIGH);

  tft.init();
  tft.setRotation(1);
  tft.setSwapBytes(true);
  #ifdef TOUCH_ENABLE
  Serial.println(F("Initialize the touch screen"));
  touchHandler.begin(240, 320);
  touchHandler.setScreenSwitchCallback(switchToNextScreen);
  touchHandler.setScreenSwitchAltCallback(toggleFees);
  #endif

  Serial.println(F("Turn on the LCD backlight"));
  pinMode(LED_PIN, OUTPUT);
  pinMode(BK_LIGHT_PIN, OUTPUT);
  digitalWrite(BK_LIGHT_PIN, BK_LIGHT_LEVEL);
}

void t_hmiDisplay_AlternateScreenState(void)
{
  int screen_state = digitalRead(TFT_BL);
  Serial.println("Switching display state");
  digitalWrite(TFT_BL, !screen_state);
}

void t_hmiDisplay_AlternateRotation(void)
{
   tft.getRotation() == 1 ? tft.setRotation(3) : tft.setRotation(1);
}

static void present(paperclip::Page page, const paperclip::Values &values) {
    paperclip::presentTft<320>(tft, 240, page, values);
}

using Screens = paperclip::Screens<present>;
DisplayDriver t_hmiDisplayDriver = Screens::driver(
    t_hmiDisplay_Init, t_hmiDisplay_AlternateScreenState, t_hmiDisplay_AlternateRotation,
    Screens::idleFrame, 320, 240);
#endif
