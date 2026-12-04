
#include "displayDriver.h"

#ifdef OLED_042_DISPLAY

#include <U8g2lib.h>
#include "paperclipOled.h"

#ifdef U8X8_HAVE_HW_SPI
#include <SPI.h>
#endif
#ifdef U8X8_HAVE_HW_I2C
#include <Wire.h>
#endif

U8G2_SSD1306_72X40_ER_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

void clearScreen(void) {
    u8g2.clearBuffer();
    u8g2.sendBuffer();
}

void serialPrint(const mining_data &data) {


  // Print hashrate to serial
  Serial.printf(">>> XBT accepted shares: %s, %s Khashes, avg. hashrate %s KH/s\n",
                data.completedShares.c_str(), data.totalKHashes.c_str(), data.currentHashRate.c_str());

  // Print extended data to serial for no display devices
  Serial.printf(">>> Pool jobs: %s\n", data.templates.c_str());
  Serial.printf(">>> Best difficulty: %s\n", data.bestDiff.c_str());
  Serial.printf(">>> Temperature: %s\n", data.temp.c_str());
  Serial.printf(">>> Total MHashes: %s\n", data.totalMHashes.c_str());
  Serial.printf(">>> Time mining: %s\n", data.timeMining.c_str());
}

void oledDisplay_Init(void)
{
  Serial.println("OLED 0.42 display driver initialized");
  Wire.begin(SDA_PIN, SCL_PIN);
  u8g2.begin();
  u8g2.clear();
  u8g2.setFlipMode(1);
  clearScreen();
}

void oledDisplay_AlternateScreenState(void)
{
  Serial.println("Switching display state");
}

void oledDisplay_AlternateRotation(void)
{
}

void oledDisplay_Screen1(unsigned long mElapsed)
{
  mining_data data = getMiningData(mElapsed);

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_helvB18_tf);
  u8g2.drawStr(0, 20, data.currentHashRate.c_str());
  u8g2.setFont(u8g2_font_helvB08_tf);
  u8g2.drawStr(0, 37, "XBT");
  u8g2.drawStr(45, 37, "kH/s");
  u8g2.sendBuffer();

  serialPrint(data);
}

void oledDisplay_Screen2(unsigned long mElapsed)
{
  mining_data data = getMiningData(mElapsed);
  char temp[18];
  snprintf(temp, sizeof(temp), "%s C", data.temp.c_str());

  u8g2.clearBuffer(); 
  u8g2.setFont(u8g2_font_helvB18_tf);
  u8g2.drawUTF8(0, 20, temp);
  u8g2.setFont(u8g2_font_5x7_tf);
  u8g2.drawStr(0, 37, "XBT CHIP TEMP");
  u8g2.sendBuffer();

  serialPrint(data);
}

void oledDisplay_LoadingScreen(void)
{
  paperclip::oledBoot(u8g2, true);
}

void oledDisplay_SetupScreen(void)
{
  paperclip::oledSetup(u8g2, true);
}

void oledDisplay_DoLedStuff(unsigned long frame)
{
}

void oledDisplay_AnimateCurrentScreen(unsigned long frame)
{
}

static void showPrice(unsigned long elapsed) {
  paperclip::oledPrice(u8g2, elapsed, true);
}

CyclicScreenFunction oledDisplayCyclicScreens[] = {oledDisplay_Screen1, oledDisplay_Screen2, showPrice};

DisplayDriver oled042DisplayDriver = {
    oledDisplay_Init,
    oledDisplay_AlternateScreenState,
    oledDisplay_AlternateRotation,
    oledDisplay_LoadingScreen,
    oledDisplay_SetupScreen,
    oledDisplayCyclicScreens,
    oledDisplay_AnimateCurrentScreen,
    oledDisplay_DoLedStuff,
    SCREENS_ARRAY_SIZE(oledDisplayCyclicScreens),
    0,
    0,
    0,
};

#endif
