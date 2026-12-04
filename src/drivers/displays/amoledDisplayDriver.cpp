#include "displayDriver.h"

#ifdef AMOLED_DISPLAY
#include <rm67162.h>
#include "paperclipPanel.h"
#include "paperclipScreens.h"
#include "rotation.h"

static int screen_state = 1;
static int screen_rotation = LANDSCAPE;

void amoledDisplay_Init(void)
{
#if TOUCH
  pinMode(38, OUTPUT);
  digitalWrite(38, OUTPUT);
#endif
  rm67162_init();
  lcd_setRotation(LANDSCAPE);
}

void amoledDisplay_AlternateScreenState(void)
{
  screen_state == 1 ? lcd_off() : lcd_on();
  screen_state ^= 1;
}

void amoledDisplay_AlternateRotation(void)
{
    screen_rotation = flipRotation(screen_rotation);
    lcd_setRotation(screen_rotation);
}

static void present(paperclip::Page page, const paperclip::Values &values) {
    static paperclip::PanelBand<536> band;
    band.present(240, page, values, [](int y, int rows, uint16_t *pixels) {
        // RM67162 transmits the raw byte stream, MSB first.
        for (int i = 0; i < 536 * rows; ++i) pixels[i] = __builtin_bswap16(pixels[i]);
        lcd_PushColors(0, y, 536, rows, pixels);
    });
}

using Screens = paperclip::Screens<present>;
DisplayDriver amoledDisplayDriver = Screens::driver(
    amoledDisplay_Init, amoledDisplay_AlternateScreenState, amoledDisplay_AlternateRotation,
    Screens::idleFrame, 536, 240);
#endif
