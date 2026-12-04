#include "displayDriver.h"

#if defined(ESP32_2432S028R) || defined(ESP32_2432S028_2USB)
#include <TFT_eSPI.h>
#include "paperclipPanel.h"
#include "paperclipScreens.h"
#include "rotation.h"
#include <TFT_eTouch.h>
#include "drivers/storage/nvMemory.h"

static TFT_eSPI tft;
extern nvMemory nvMem;
extern TSettings Settings;
extern monitor_data mMonitor;
static SPIClass hSPI(HSPI);
static TFT_eTouch<TFT_eSPI> touch(tft, ETOUCH_CS, 0xFF, hSPI);

void esp32_2432S028R_Init(void)
{
  tft.init();
  nvMem.loadConfig(&Settings);
  tft.invertDisplay(Settings.invertColors);
  tft.setRotation(LANDSCAPE);
  tft.setSwapBytes(true); // Swap the colour byte order when rendering
  if (Settings.invertColors) {
    tft.writecommand(ILI9341_GAMMASET);
    tft.writedata(2);
    delay(120);
    tft.writecommand(ILI9341_GAMMASET); //Gamma curve selected
    tft.writedata(1);
  }
  hSPI.begin(TOUCH_CLK, TOUCH_MISO, TOUCH_MOSI, ETOUCH_CS);
  touch.init();

  TFT_eTouchBase::Calibation calibation = { 233, 3785, 3731, 120, 2 };
  touch.setCalibration(calibation);

  // Configuring screen backlight brightness using ledcontrol channel 0.
  // Using 5000Hz in 8bit resolution, which gives 0-255 possible duty cycle setting.
  ledcSetup(0, 5000, 8);
  ledcAttachPin(TFT_BL, 0);
  ledcWrite(0, Settings.Brightness);

  pinMode(LED_PIN, OUTPUT);
  pinMode(LED_PIN_B, OUTPUT);
  pinMode(LED_PIN_G, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(LED_PIN_B, HIGH);
  digitalWrite(LED_PIN_G, HIGH);
}

void esp32_2432S028R_AlternateScreenState(void)
{
  Serial.println("Switching display state");
  int screen_state_duty = ledcRead(0);
  // Switching the duty cycle for the ledc channel, where the TFT_BL pin is attached.
  if (screen_state_duty > 0) {
    ledcWrite(0, 0);
  } else {
    ledcWrite(0, Settings.Brightness);
  }
}

void esp32_2432S028R_AlternateRotation(void)
{
  tft.setRotation( flipRotation(tft.getRotation()) );
}

static void pollTouchAndLeds(unsigned long) {
    static unsigned long lastTouch = 0, lastBlink = 0;
    unsigned long now = millis();
    if (now - lastTouch >= 500) {
        int16_t x, y;
        if (touch.getXY(x, y)) {
            if (x > 235 && y < 16) esp32_2432S028R_AlternateScreenState();
            else {
                int count = currentDisplayDriver->num_cyclic_screens;
                int &page = currentDisplayDriver->current_cyclic_screen;
                page = (page + (x > 160 ? 1 : count - 1)) % count;
            }
            lastTouch = now;
        }
    }
    if (mMonitor.NerdStatus == NM_waitingConfig) digitalWrite(LED_PIN, LOW);
    else if (now - lastBlink >= 500) {
        if (mMonitor.NerdStatus == NM_Connecting) {
            digitalWrite(LED_PIN, HIGH);
            digitalWrite(LED_PIN_B, LOW);
        } else {
            digitalWrite(LED_PIN_B, HIGH);
            digitalWrite(LED_PIN, !digitalRead(LED_PIN));
        }
        lastBlink = now;
    }
}

static void present(paperclip::Page page, const paperclip::Values &values) {
    paperclip::Values frame = values;
    String price;
    if (page == paperclip::Page::Mining) {
        price = getCachedXbtPrice();
        frame.miningPrice = price.c_str();
    }
    paperclip::presentTft<320>(tft, 240, page, frame);
}

using Screens = paperclip::Screens<present>;
DisplayDriver esp32_2432S028RDriver = Screens::driver(
    esp32_2432S028R_Init, esp32_2432S028R_AlternateScreenState, esp32_2432S028R_AlternateRotation,
    pollTouchAndLeds, 320, 240);
#endif
