#include "displayDriver.h"

#ifdef DONGLE_DISPLAY
#include <TFT_eSPI.h>
#include "paperclipPanel.h"
#include "paperclipScreens.h"
#include "rotation.h"
#include <FastLED.h>

static TFT_eSPI tft;
#define MAX_BRIGHTNESS 16
#define SLOW_FADE 1
#define FAST_FADE 4

CRGB leds(0, 0, 0);
int brightness = 0;
int fadeDirection = 1;
int fadeAmount = 0;

extern monitor_data mMonitor;

void dongleDisplay_Init(void)
{
  #ifdef USE_LED
  FastLED.addLeds<APA102, LED_DI_PIN, LED_CI_PIN, BGR>(&leds, 1);
  FastLED.show();
  #endif // USE_LED

  tft.init();
  tft.setRotation(LANDSCAPE_INVERTED);
  tft.setSwapBytes(true);
}

void dongleDisplay_AlternateScreenState(void)
{
  int screen_state = digitalRead(TFT_BL);
  Serial.println("Switching display state");
  digitalWrite(TFT_BL, !screen_state);
}

void dongleDisplay_AlternateRotation(void)
{
  tft.setRotation( flipRotation(tft.getRotation()) );
}
void dongleDisplay_DoLedStuff(unsigned long frame)
{
#ifdef USE_LED
  if (digitalRead(TFT_BL))
  {
    FastLED.clear(true);
    return;
  }

  switch (mMonitor.NerdStatus)
  {
  case NM_waitingConfig:
    brightness = MAX_BRIGHTNESS;
    leds.setRGB(255, 255, 0);
    fadeAmount = 0;
    break;

  case NM_Connecting:
    leds.setRGB(0, 0, 255);
    fadeAmount = SLOW_FADE;
    break;

  case NM_hashing:
    leds.setRGB(0, 0, 255);
    fadeAmount = FAST_FADE;
    break;
  }

  leds.fadeLightBy(0xFF - brightness);
  FastLED.show();

  brightness = brightness + (fadeDirection * fadeAmount);
  if (brightness <= 0 || brightness >= MAX_BRIGHTNESS)
  {
    fadeDirection = -fadeDirection;
  }
  brightness = constrain(brightness, 0, MAX_BRIGHTNESS);
#endif
}
static void present(paperclip::Page page, const paperclip::Values &values) {
    paperclip::presentTft<160>(tft, 80, page, values);
}

using Screens = paperclip::Screens<present>;
DisplayDriver dongleDisplayDriver = Screens::driver(
    dongleDisplay_Init, dongleDisplay_AlternateScreenState, dongleDisplay_AlternateRotation,
    dongleDisplay_DoLedStuff, 160, 80);
#endif
