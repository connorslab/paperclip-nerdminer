#include "displayDriver.h"

#ifdef WT32_DISPLAY

#define LGFX_USE_V1

#include <WiFi.h>
#include <Wire.h>
#include <SPI.h>
#include <LovyanGFX.hpp>
#include <lvgl.h>

#include "monitor.h"
#include "drivers/storage/storage.h"
#include "wManager.h"
#include "paperclipScreens.h"

extern monitor_data mMonitor;
extern TSettings Settings;

#ifdef PLUS

#define SCR 30
class LGFX : public lgfx::LGFX_Device
{
  lgfx::Panel_ST7796 _panel_instance;
  lgfx::Bus_Parallel8 _bus_instance;
  lgfx::Light_PWM _light_instance;
  lgfx::Touch_FT5x06 _touch_instance;

public:
  LGFX(void)
  {
    {
      auto cfg = _bus_instance.config();
      cfg.port = 0;
      cfg.freq_write = 40000000;
      cfg.pin_wr = 47; // pin number connecting WR
      cfg.pin_rd = -1; // pin number connecting RD
      cfg.pin_rs = 0;  // Pin number connecting RS(D/C)
      cfg.pin_d0 = 9;  // pin number connecting D0
      cfg.pin_d1 = 46; // pin number connecting D1
      cfg.pin_d2 = 3;  // pin number connecting D2
      cfg.pin_d3 = 8;  // pin number connecting D3
      cfg.pin_d4 = 18; // pin number connecting D4
      cfg.pin_d5 = 17; // pin number connecting D5
      cfg.pin_d6 = 16; // pin number connecting D6
      cfg.pin_d7 = 15; // pin number connecting D7
      _bus_instance.config(cfg);              // Apply the settings to the bus.
      _panel_instance.setBus(&_bus_instance); // Sets the bus to the panel.
    }
    {                                      // Set display panel control.
      auto cfg = _panel_instance.config(); // Get the structure for display panel settings.
      cfg.pin_cs = -1;   // Pin number to which CS is connected (-1 = disable)
      cfg.pin_rst = 4;   // pin number where RST is connected (-1 = disable)
      cfg.pin_busy = -1; // pin number to which BUSY is connected (-1 = disable)
      // * The following setting values ​​are set to general default values ​​for each panel, and the pin number (-1 = disable) to which BUSY is connected, so please try commenting out any unknown items.
      cfg.memory_width = 320;  // Maximum width supported by driver IC
      cfg.memory_height = 480; // Maximum height supported by driver IC
      cfg.panel_width = 320;   // actual displayable width
      cfg.panel_height = 480;  // actual displayable height
      cfg.offset_x = 0;        // Panel offset in X direction
      cfg.offset_y = 0;        // Panel offset in Y direction
      cfg.offset_rotation = 2;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits = 1;
      cfg.readable = false;
      cfg.invert = true;
      cfg.rgb_order = false;
      cfg.dlen_16bit = false;
      cfg.bus_shared = true;
      _panel_instance.config(cfg);
    }

    {                                      // Set backlight control. (delete if not necessary)
      auto cfg = _light_instance.config(); // Get the structure for backlight configuration.
      cfg.pin_bl = 45;     // pin number to which the backlight is connected
      cfg.invert = false;  // true to invert backlight brightness
      cfg.freq = 44100;    // backlight PWM frequency
      cfg.pwm_channel = 0; // PWM channel number to use
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance); // Sets the backlight to the panel.
    }
    { // Configure settings for touch screen control. (delete if not necessary)
      auto cfg = _touch_instance.config();
      cfg.x_min = 0;   // Minimum X value (raw value) obtained from the touchscreen
      cfg.x_max = 319; // Maximum X value (raw value) obtained from the touchscreen
      cfg.y_min = 0;   // Minimum Y value obtained from touchscreen (raw value)
      cfg.y_max = 479; // Maximum Y value (raw value) obtained from the touchscreen
      cfg.pin_int = 7; // pin number to which INT is connected
      cfg.bus_shared = false;
      cfg.offset_rotation = 0;
      // For I2C connection
      cfg.i2c_port = 0;    // Select I2C to use (0 or 1)
      cfg.i2c_addr = 0x38; // I2C device address number
      cfg.pin_sda = 6;     // pin number where SDA is connected
      cfg.pin_scl = 5;     // pin number to which SCL is connected
      cfg.freq = 400000;   // set I2C clock
      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance); // Set the touchscreen to the panel.
    }
    setPanel(&_panel_instance); // Sets the panel to use.
  }
};

#else

#define SCR 8
class LGFX : public lgfx::LGFX_Device
{
  lgfx::Panel_ST7796 _panel_instance;
  lgfx::Bus_SPI _bus_instance;
  lgfx::Light_PWM _light_instance;
  lgfx::Touch_FT5x06 _touch_instance;

public:
  LGFX(void)
  {
    {
      auto cfg = _bus_instance.config(); // Get the structure for bus configuration.
      // SPI bus settings
      cfg.spi_host = VSPI_HOST; // Select the SPI to use ESP32-S2,C3 : SPI2_HOST or SPI3_HOST / ESP32 : VSPI_HOST or HSPI_HOST
      // * With the ESP-IDF version upgrade, VSPI_HOST and HSPI_HOST descriptions are deprecated, so if an error occurs, use SPI2_HOST and SPI3_HOST instead.
      cfg.spi_mode = 3;                  // Set SPI communication mode (0 ~ 3)
      cfg.freq_write = 27000000;         // SPI clock when sending (up to 80MHz, rounded to 80MHz divided by an integer)
      cfg.freq_read = 6000000;           // SPI clock when receiving
      cfg.spi_3wire = false;             // set to true if receiving on MOSI pin
      cfg.use_lock = true;               // set to true to use transaction lock
      cfg.dma_channel = SPI_DMA_CH_AUTO; // Set the DMA channel to use (0=not use DMA / 1=1ch / 2=ch / SPI_DMA_CH_AUTO=auto setting)
      // * With the ESP-IDF version upgrade, SPI_DMA_CH_AUTO (automatic setting) is recommended for the DMA channel. Specifying 1ch and 2ch is deprecated.
      cfg.pin_sclk = 14; // set SPI SCLK pin number
      cfg.pin_mosi = 13; // Set MOSI pin number for SPI
      cfg.pin_miso = -1; // set SPI MISO pin number (-1 = disable)
      cfg.pin_dc = 21;   // Set SPI D/C pin number (-1 = disable)
      _bus_instance.config(cfg);              // Apply the settings to the bus.
      _panel_instance.setBus(&_bus_instance); // Sets the bus to the panel.
    }
    {                                      // Set display panel control.
      auto cfg = _panel_instance.config(); // Get the structure for display panel settings.
      cfg.pin_cs = 15;   // Pin number to which CS is connected (-1 = disable)
      cfg.pin_rst = 22;  // pin number where RST is connected (-1 = disable)
      cfg.pin_busy = -1; // pin number to which BUSY is connected (-1 = disable)
      // * The following setting values ​​are set to general default values ​​for each panel, and the pin number (-1 = disable) to which BUSY is connected, so please try commenting out any unknown items.
      cfg.memory_width = 320;  // Maximum width supported by driver IC
      cfg.memory_height = 480; // Maximum height supported by driver IC
      cfg.panel_width = 320;   // actual displayable width
      cfg.panel_height = 480;  // actual displayable height
      cfg.offset_x = 0;        // Panel offset in X direction
      cfg.offset_y = 0;        // Panel offset in Y direction
      cfg.offset_rotation = 0;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits = 1;
      cfg.readable = false;
      cfg.invert = false;
      cfg.rgb_order = false;
      cfg.dlen_16bit = false;
      cfg.bus_shared = false;
      _panel_instance.config(cfg);
    }
    {                                      // Set backlight control. (delete if not necessary)
      auto cfg = _light_instance.config(); // Get the structure for backlight configuration.
      cfg.pin_bl = 23;     // pin number to which the backlight is connected
      cfg.invert = false;  // true to invert backlight brightness
      cfg.freq = 44100;    // backlight PWM frequency
      cfg.pwm_channel = 1; // PWM channel number to use
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance); // Sets the backlight to the panel.
    }
    { // Configure settings for touch screen control. (delete if not necessary)
      auto cfg = _touch_instance.config();
      cfg.x_min = 0;    // Minimum X value (raw value) obtained from the touchscreen
      cfg.x_max = 319;  // Maximum X value (raw value) obtained from the touchscreen
      cfg.y_min = 0;    // Minimum Y value obtained from touchscreen (raw value)
      cfg.y_max = 479;  // Maximum Y value (raw value) obtained from the touchscreen
      cfg.pin_int = 39; // pin number to which INT is connected
      cfg.bus_shared = false;
      cfg.offset_rotation = 0;
      // For I2C connection
      cfg.i2c_port = 1;    // Select I2C to use (0 or 1)
      cfg.i2c_addr = 0x38; // I2C device address number
      cfg.pin_sda = 18;    // pin number where SDA is connected
      cfg.pin_scl = 19;    // pin number to which SCL is connected
      cfg.freq = 400000;   // set I2C clock
      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance); // Set the touchscreen to the panel.
    }
    setPanel(&_panel_instance); // Sets the panel to use.
  }
};

#endif

// Create an instance of the prepared class.
LGFX tft;
/* Change to your screen resolution */
static const uint32_t screenWidth = 480;
static const uint32_t screenHeight = 320;
static lv_disp_draw_buf_t draw_buf;
static lv_disp_drv_t disp_drv;
static lv_color_t disp_draw_buf[screenWidth * SCR];
static lv_color_t disp_draw_buf2[screenWidth * SCR];

/* Display flushing */
void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
{
  if (tft.getStartCount() == 0)
  {
    tft.endWrite();
  }

  tft.pushImageDMA(area->x1, area->y1, area->x2 - area->x1 + 1, area->y2 - area->y1 + 1, (lgfx::swap565_t *)&color_p->full);

  tft.waitDMA();
  lv_disp_flush_ready(disp); /* tell lvgl that flushing is done */
}

/*Read the touchpad*/
void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data)
{
  uint16_t touchX, touchY;

  bool touched = tft.getTouch(&touchX, &touchY);

  if (!touched)
  {
    data->state = LV_INDEV_STATE_REL;
  }
  else
  {
    data->state = LV_INDEV_STATE_PR;

    /*Set the coordinates*/
    data->point.x = touchX;
    data->point.y = touchY;
  }

}

// The controller, DMA flush and touch calibration above are board-specific.
// LVGL owns the widgets on these touch panels, including brightness and reset.
namespace {
using paperclip::Page;
using paperclip::Values;

lv_obj_t *body, *tabs, *title, *hero, *key[4], *reading[4], *settings, *deviceInfo;
lv_obj_t *tabButtons[6];
const char *const tabNames[] = {"Miner", "Clock", "Chain", "Price", "Work", "Device"};

lv_obj_t *label(lv_obj_t *parent, int x, int y, const lv_font_t *font, uint32_t color) {
    lv_obj_t *obj = lv_label_create(parent);
    lv_label_set_text(obj, "");
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    return obj;
}

lv_obj_t *group(lv_obj_t *parent, int y, int h) {
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(obj, 0, y);
    lv_obj_set_size(obj, 480, h);
    return obj;
}

void visible(lv_obj_t *obj, bool show) {
    if (show) lv_obj_clear_flag(obj, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

void activateTab(int active) {
    for (int i = 0; i < 6; ++i) {
        lv_obj_set_style_bg_color(tabButtons[i], lv_color_hex(i == active ? 0xa5401b : 0x16283f), 0);
    }
}

void selectTab(lv_event_t *event) {
    currentDisplayDriver->current_cyclic_screen = static_cast<int>(reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
}

void createWidgets() {
    lv_obj_t *screen = lv_scr_act();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x0c182b), 0);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    static lv_img_dsc_t logo{};
    logo.header.cf = LV_IMG_CF_ALPHA_4BIT;
    logo.header.w = logo.header.h = 32;
    logo.data_size = sizeof(paperclip::mark32);
    logo.data = paperclip::mark32;
    lv_obj_t *img = lv_img_create(screen);
    lv_img_set_src(img, &logo);
    lv_obj_set_pos(img, 14, 6);
    lv_obj_set_style_img_recolor(img, lv_color_hex(0xf56835), 0);
    lv_obj_set_style_img_recolor_opa(img, LV_OPA_COVER, 0);
    lv_label_set_text(label(screen, 55, 8, &lv_font_montserrat_24, 0xf8f8f5), "Paperclip");
    lv_label_set_text(label(screen, 414, 10, &lv_font_montserrat_20, 0xf56835), "XBT");

    body = group(screen, 46, 216);
    title = label(body, 14, 2, &lv_font_montserrat_16, 0xf56835);
    hero = label(body, 12, 25, &lv_font_montserrat_40, 0xf8f8f5);
    for (int i = 0; i < 4; ++i) {
        int x = 14 + (i % 2) * 234, y = 88 + (i / 2) * 62;
        key[i] = label(body, x, y, &lv_font_montserrat_14, 0xb0c6d9);
        reading[i] = label(body, x, y + 18, &lv_font_montserrat_20, 0xf8f8f5);
    }

    tabs = group(screen, 266, 54);
    for (int i = 0; i < 6; ++i) {
        lv_obj_t *btn = tabButtons[i] = lv_btn_create(tabs);
        lv_obj_set_pos(btn, 2 + 80*i, 0);
        lv_obj_set_size(btn, 76, 48);
        lv_obj_add_event_cb(btn, selectTab, LV_EVENT_CLICKED, reinterpret_cast<void *>(static_cast<uintptr_t>(i)));
        lv_obj_t *text = lv_label_create(btn);
        lv_label_set_text(text, tabNames[i]);
        lv_obj_center(text);
    }

    settings = group(screen, 46, 216);
    deviceInfo = label(settings, 14, 0, &lv_font_montserrat_16, 0xf8f8f5);
    lv_obj_set_width(deviceInfo, 450);
    lv_label_set_text(label(settings, 14, 136, &lv_font_montserrat_14, 0xb0c6d9), "Brightness");
    lv_obj_t *slider = lv_slider_create(settings);
    lv_slider_set_range(slider, 1, 255);
    lv_slider_set_value(slider, tft.getBrightness(), LV_ANIM_OFF);
    lv_obj_set_pos(slider, 18, 172);
    lv_obj_set_size(slider, 220, 16);
    lv_obj_set_style_bg_color(slider, lv_color_hex(0xf56835), LV_PART_INDICATOR);
    lv_obj_add_event_cb(slider, [](lv_event_t *e) { tft.setBrightness(lv_slider_get_value(lv_event_get_target(e))); },
                        LV_EVENT_VALUE_CHANGED, nullptr);
    lv_obj_t *reset = lv_btn_create(settings);
    lv_obj_set_pos(reset, 275, 149);
    lv_obj_set_size(reset, 185, 52);
    lv_obj_set_style_bg_color(reset, lv_color_hex(0xa5401b), 0);
    lv_obj_add_event_cb(reset, [](lv_event_t *) { reset_configuration(); }, LV_EVENT_LONG_PRESSED, nullptr);
    lv_obj_t *resetText = lv_label_create(reset);
    lv_label_set_text(resetText, "Hold to reset");
    lv_obj_center(resetText);
    visible(settings, false);
    visible(tabs, false);
}

void metric(int i, const char *name, const char *s) {
    lv_label_set_text(key[i], name);
    lv_label_set_text(reading[i], s);
}

void present(Page page, const Values &v) {
    visible(settings, false);
    visible(body, true);
    bool startup = page == Page::Boot || page == Page::Setup;
    visible(tabs, !startup);
    if (!startup) activateTab(currentDisplayDriver->current_cyclic_screen);
    for (int i = 0; i < 4; ++i) metric(i, "", "");
    const char *heading = "", *value = "";
    switch (page) {
        case Page::Boot:
            heading = "XBT MINER"; value = v.version;
            break;
        case Page::Setup:
            heading = "WI-FI SETUP"; value = v.ssid;
            metric(0, "PASSWORD", v.password);
            break;
        case Page::Mining:
            heading = "HASHRATE / kH/s"; value = v.rate;
            metric(0, "ACCEPTED SHARES", v.shares);
            metric(1, "BEST DIFFICULTY", v.best);
            metric(2, "POOL JOBS", v.templates);
            metric(3, "TOTAL MH", v.megahashes);
            break;
        case Page::Clock:
            heading = "LOCAL TIME"; value = v.time;
            metric(0, "UPTIME (D HMS)", v.uptime);
            metric(1, "CHIP TEMP / C", v.temperature);
            break;
        case Page::Network:
            heading = "XBT BLOCK HEIGHT"; value = v.height;
            metric(0, "NETWORK / EH/s", v.networkRate);
            metric(1, "DIFFICULTY", v.difficulty);
            metric(2, "30-MIN FEE", v.fee);
            metric(3, "UNTIL HALVING", v.remaining);
            break;
        case Page::Price:
            heading = "XBT PRICE / USD"; value = v.price;
            metric(0, "BLOCK HEIGHT", v.height);
            metric(1, "LOCAL TIME", v.time);
            break;
        case Page::Work:
            heading = "POOL JOBS"; value = v.templates;
            metric(0, "TOTAL MH", v.megahashes);
            metric(1, "UPTIME (D HMS)", v.uptime);
            metric(2, "ACCEPTED SHARES", v.shares);
            metric(3, "BEST DIFFICULTY", v.best);
            break;
        case Page::Fees: break; // Only available on T-HMI.
    }
    lv_label_set_text(title, heading);
    lv_label_set_text(hero, value);
    if (startup) lv_refr_now(nullptr);
}

void showSettings(unsigned long) {
    visible(body, false);
    visible(settings, true);
    visible(tabs, true);
    activateTab(5);
    lv_label_set_text_fmt(deviceInfo, "Pool  %s:%d\nIP  %s\nXBT address  %s\nFirmware  %s",
        Settings.PoolAddress.c_str(), Settings.PoolPort, WiFi.localIP().toString().c_str(),
        Settings.BtcWallet, CURRENT_VERSION);
}
} // namespace

void wt32Display_Init(void)
{
  Serial.println("M5stack display driver initialized");
  tft.init();
  tft.initDMA();
  tft.startWrite();
  lv_init();

  // Setting display to landscape
  if (tft.width() < tft.height())
    tft.setRotation(tft.getRotation() ^ 1);

  Serial.print("Width: ");
  Serial.print(screenWidth);
  Serial.print("\tHeight: ");
  Serial.println(screenHeight);

  if (!disp_draw_buf)
  {
    Serial.println("LVGL disp_draw_buf allocate failed!");
  }
  else
  {
    Serial.print("Display buffer size: ");
    lv_disp_draw_buf_init(&draw_buf, disp_draw_buf, disp_draw_buf2, screenWidth * SCR);
    /* Initialize the display */
    lv_disp_drv_init(&disp_drv);
    /* Change the following line to your display resolution */
    disp_drv.hor_res = screenWidth;
    disp_drv.ver_res = screenHeight;
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);
    /* Initialize the input device driver */
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = my_touchpad_read;
    lv_indev_drv_register(&indev_drv);

    createWidgets();
    lv_timer_handler();
  }  
}

void wt32Display_AlternateScreenState(void)
{
}

void wt32Display_AlternateRotation(void)
{
}

using Screens = paperclip::Screens<present>;
static CyclicScreenFunction pages[] = {
    Screens::show<Page::Mining>, Screens::show<Page::Clock>, Screens::show<Page::Network>,
    Screens::show<Page::Price>, Screens::show<Page::Work>, showSettings,
};

static void pollTouch(unsigned long) { lv_timer_handler(); }

DisplayDriver wt32DisplayDriver = {
    wt32Display_Init, wt32Display_AlternateScreenState, wt32Display_AlternateRotation,
    Screens::boot, Screens::setup, pages, Screens::idleFrame, pollTouch,
    SCREENS_ARRAY_SIZE(pages), 0, 480, 320,
};
#endif
