#include <lvgl.h>

#include <Arduino_GFX_Library.h>
#include "TCA9554.h"
#include "TouchDrvFT6X36.hpp"

#include <SD_MMC.h>

#define GFX_BL 6  // default backlight pin, you may replace DF_GFX_BL to actual backlight pin

#define SPI_MISO 2
#define SPI_MOSI 1
#define SPI_SCLK 5

#define LCD_CS 0
#define LCD_DC 3
#define LCD_RST -1
#define LCD_HOR_RES 320
#define LCD_VER_RES 480

#define I2C_SDA 8
#define I2C_SCL 7

int clk = 11;
int cmd = 10;
int d0 = 9;

TCA9554 TCA(0x20);

Arduino_DataBus *bus = new Arduino_ESP32SPI(LCD_DC /* DC */, LCD_CS /* CS */, SPI_SCLK /* SCK */, SPI_MOSI /* MOSI */, SPI_MISO /* MISO */);
Arduino_GFX *gfx = new Arduino_ST7796(
  bus, LCD_RST /* RST */, 1 /* rotation */, true, LCD_HOR_RES, LCD_VER_RES);

TouchDrvFT6X36 touch;

uint32_t screenWidth;
uint32_t screenHeight;
uint32_t bufSize;
lv_disp_draw_buf_t draw_buf;
lv_color_t *disp_draw_buf1;
lv_color_t *disp_draw_buf2;
lv_disp_drv_t disp_drv;

extern void lv_fs_fatfs_init(void);

/* Display flushing */
void my_disp_flush(lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p) {
#ifndef DIRECT_MODE
  uint32_t w = (area->x2 - area->x1 + 1);
  uint32_t h = (area->y2 - area->y1 + 1);

#if (LV_COLOR_16_SWAP != 0)
  gfx->draw16bitBeRGBBitmap(area->x1, area->y1, (uint16_t *)&color_p->full, w, h);
#else
  gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t *)&color_p->full, w, h);
#endif
#endif  // #ifndef DIRECT_MODE

  lv_disp_flush_ready(disp_drv);
}

/*Read the touchpad*/
void my_touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data) {
  int16_t x[1], y[1];
  uint8_t touched = touch.getPoint(x, y, 1);

  if (touched) {
    data->state = LV_INDEV_STATE_PR;

    /*Set the coordinates*/
    data->point.x = y[0];
    data->point.y = (320-1) - x[0];
    Serial.printf("raw=(%d,%d) mapped=(%d,%d) act_scr=%p\n", x[0], y[0], data->point.x, data->point.y, lv_scr_act());
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}

void lcd_reset(void) {
  TCA.write1(1, 1);
  delay(10);
  TCA.write1(1, 0);
  delay(10);
  TCA.write1(1, 1);
  delay(200);
}

// Creating the UI screens
lv_obj_t * boot_scr;
lv_obj_t * home_scr;
lv_obj_t * stg_scr;

lv_obj_t *img;
lv_obj_t *stg_btn;
lv_obj_t *l_stg;
lv_obj_t *l_test;

lv_area_t coords;

// Defines the event when the logo is pressed on the boot screen
void activate_scr( lv_event_t * event) {
  lv_obj_t *scr = (lv_obj_t *)lv_event_get_user_data(event);
  lv_scr_load(scr);
}

void setup() {

  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);
  TCA.begin();
  TCA.pinMode1(1,OUTPUT);
  lcd_reset();
  Serial.println("Arduino_GFX Hello World example");

  if (!touch.begin(Wire, FT6X36_SLAVE_ADDRESS)) {
    Serial.println("Failed to find FT6X36 - check your wiring!");
    while (1) {
      delay(1000);
    }
  }
  // Init Display
  if (!gfx->begin()) {
    Serial.println("gfx->begin() failed!");
  }

  gfx->fillScreen(RGB565_BLACK);

#ifdef GFX_BL
  pinMode(GFX_BL, OUTPUT);
  digitalWrite(GFX_BL, HIGH);
#endif

  if (!SD_MMC.setPins(clk, cmd, d0)) {
    while (1) {
      Serial.println("Pin change failed!");
      delay(1000);
    }
  }
  if (!SD_MMC.begin("/sdcard", true)) {
    while (1) {
      Serial.println(F("ERROR: File System Mount Failed!"));
      delay(1000);
    }
  }

  lv_init();

  screenWidth = gfx->width();
  screenHeight = gfx->height();

  bufSize = screenWidth * 120;

  disp_draw_buf1 = (lv_color_t *)heap_caps_malloc(bufSize * 2, MALLOC_CAP_DEFAULT | MALLOC_CAP_8BIT);

  disp_draw_buf2 = (lv_color_t *)heap_caps_malloc(bufSize * 2, MALLOC_CAP_DEFAULT | MALLOC_CAP_8BIT);

  lv_disp_draw_buf_init(&draw_buf, disp_draw_buf1, disp_draw_buf2, bufSize);

  /* Initialize the display */
  lv_disp_drv_init(&disp_drv);
  /* Change the following line to your display resolution */
  disp_drv.hor_res = screenWidth;
  disp_drv.ver_res = screenHeight;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;

  lv_disp_drv_register(&disp_drv);


  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touchpad_read;
  lv_indev_drv_register(&indev_drv);

  lv_fs_fatfs_init();

  // Creating the UI screens
  boot_scr = lv_obj_create(NULL);
  home_scr = lv_obj_create(NULL);
  stg_scr = lv_obj_create(NULL);

  img = lv_img_create(boot_scr);
  stg_btn = lv_btn_create(home_scr);
  l_stg = lv_label_create(stg_btn);
  l_test = lv_label_create(stg_scr);

  Serial.printf("Home Screen = %p\n", home_scr);

  // Adding the HPRC Logo image to the boot screen
  lv_obj_align(img, LV_ALIGN_CENTER, 0, 0);
  lv_img_set_src(img, "S:images/logo.png");
  lv_obj_add_flag(img, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(img, activate_scr, LV_EVENT_CLICKED, home_scr);

  // Adding a button for the settings menu to the home screen
  lv_obj_align(stg_btn, LV_ALIGN_CENTER, 0, 0);
  lv_obj_set_align(l_stg, LV_ALIGN_CENTER);
  lv_label_set_text(l_stg, "Settings");
  lv_obj_add_flag(stg_btn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(stg_btn, activate_scr, LV_EVENT_CLICKED, stg_scr);

  // Adding a label to the settings screen
  lv_obj_set_align(l_test, LV_ALIGN_CENTER);

  lv_scr_load(boot_scr);

  Serial.println("Setup done");
}

void loop() {
  lv_timer_handler(); /* let the GUI do its work */
  delay(1);
}
