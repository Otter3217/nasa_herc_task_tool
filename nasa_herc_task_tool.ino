// This is the main file for the NASA HERC Task Tool project. It initializes the display, touch controller, and sets up the user interface using LVGL.
// It also handles the main loop for the application.

#include <lvgl.h>
#include <Arduino_GFX_Library.h>
#include "TCA9554.h"
#include "TouchDrvFT6X36.hpp"
#include <SD_MMC.h>

#define GFX_BL 6  // default backlight pin, you may replace DF_GFX_BL to actual backlight pin

// Define the SPI pins for the display
#define SPI_MISO 2
#define SPI_MOSI 1
#define SPI_SCLK 5

// Define the pins for the display control
#define LCD_CS 0
#define LCD_DC 3
#define LCD_RST -1
#define LCD_HOR_RES 320
#define LCD_VER_RES 480

// Define the I2C pins for the touch controller
#define I2C_SDA 8
#define I2C_SCL 7

// Define the I2C address for the touch controller
int clk = 11;
int cmd = 10;
int d0 = 9;

TCA9554 TCA(0x20);

// Create the display and touch objects
Arduino_DataBus *bus = new Arduino_ESP32SPI(LCD_DC /* DC */, LCD_CS /* CS */, SPI_SCLK /* SCK */, SPI_MOSI /* MOSI */, SPI_MISO /* MISO */);
Arduino_GFX *gfx = new Arduino_ST7796(
  bus, LCD_RST /* RST */, 1 /* rotation */, true, LCD_HOR_RES, LCD_VER_RES);

TouchDrvFT6X36 touch;

// Define the screen dimensions and buffer size
uint32_t screenWidth;
uint32_t screenHeight;
uint32_t bufSize;
lv_disp_draw_buf_t draw_buf;
lv_color_t *disp_draw_buf1;
lv_color_t *disp_draw_buf2;
lv_disp_drv_t disp_drv;

// Forward declaration of the LVGL file system initialization function
extern void lv_fs_fatfs_init(void);

// Function to flush the buffer to the display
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

// Function to read the touchpad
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

// Function to reset the LCD using the TCA9554 I/O expander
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
lv_obj_t * pic_scr;
lv_obj_t * radio_scr;
lv_obj_t * cam_scr;
lv_obj_t * dist_scr;

// Creating the UI element for the boot screen
lv_obj_t *img;

// Creating the UI elements for the home screen
lv_obj_t *stg_btn;
lv_obj_t *l_stg;
lv_obj_t *pic_btn;
lv_obj_t *l_pic;
lv_obj_t *radio_btn;
lv_obj_t *l_radio;
lv_obj_t *cam_btn;
lv_obj_t *l_cam;
lv_obj_t *dist_btn;
lv_obj_t *l_dist;

// Creating the UI elements for the settings screen
lv_obj_t *l_test;
lv_obj_t *home_stg;

// Creating the UI elements for the picture screen
lv_obj_t *home_pic;

// Creating the UI elements for the radio screen
lv_obj_t *home_radio;

// Creating the UI elements for the camera screen
lv_obj_t *home_cam;

// Creating the UI elements for the distance screen
lv_obj_t *home_dist;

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

  // Defining the UI screens
  boot_scr = lv_obj_create(NULL);
  home_scr = lv_obj_create(NULL);
  stg_scr = lv_obj_create(NULL);
  pic_scr = lv_obj_create(NULL);
  radio_scr = lv_obj_create(NULL);
  cam_scr = lv_obj_create(NULL);
  dist_scr = lv_obj_create(NULL);

  // Defining the UI elements for the boot screen
  img = lv_img_create(boot_scr);

  // Defining the UI elements for the home screen
  stg_btn = lv_btn_create(home_scr);
  l_stg = lv_label_create(stg_btn);
  pic_btn = lv_btn_create(home_scr);
  l_pic = lv_label_create(pic_btn);
  radio_btn = lv_btn_create(home_scr);
  l_radio = lv_label_create(radio_btn);
  cam_btn = lv_btn_create(home_scr);
  l_cam = lv_label_create(cam_btn);
  dist_btn = lv_btn_create(home_scr);
  l_dist = lv_label_create(dist_btn);

  // Defining the UI elements for the settings screen
  l_test = lv_label_create(stg_scr);
  home_stg = lv_img_create(stg_scr);

  // Defining the UI elements for the picture screen
  home_pic = lv_img_create(pic_scr);

  // Defining the UI elements for the radio screen
  home_radio = lv_img_create(radio_scr);

  // Defining the UI elements for the camera screen
  home_cam = lv_img_create(cam_scr);

  // Defining the UI elements for the distance screen
  home_dist = lv_img_create(dist_scr);

  // Adding the HPRC Logo image to the boot screen
  lv_obj_align(img, LV_ALIGN_CENTER, 0, 0);
  lv_img_set_src(img, "S:images/HPRC_logo.png");
  lv_obj_add_flag(boot_scr, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(boot_scr, activate_scr, LV_EVENT_CLICKED, home_scr);

  // Adding a button for the settings menu to the home screen
  lv_obj_align(stg_btn, LV_ALIGN_CENTER, -120, -80);
  lv_obj_set_align(l_stg, LV_ALIGN_CENTER);
  lv_label_set_text(l_stg, "Settings");
  lv_obj_add_flag(stg_btn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(stg_btn, activate_scr, LV_EVENT_CLICKED, stg_scr);

  // Adding a button for the picture menu to the home screen
  lv_obj_align(pic_btn, LV_ALIGN_CENTER, 120, 80);
  lv_obj_set_align(l_pic, LV_ALIGN_CENTER);
  lv_label_set_text(l_pic, "Pictures");
  lv_obj_add_flag(pic_btn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(pic_btn, activate_scr, LV_EVENT_CLICKED, pic_scr);

  // Adding a button for the radio menu to the home screen
  lv_obj_align(radio_btn, LV_ALIGN_CENTER, -120, 0);
  lv_obj_set_align(l_radio, LV_ALIGN_CENTER);
  lv_label_set_text(l_radio, "Radio Control");
  lv_obj_add_flag(radio_btn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(radio_btn, activate_scr, LV_EVENT_CLICKED, radio_scr);

  // Adding a button for the camera menu to the home screen
  lv_obj_align(cam_btn, LV_ALIGN_CENTER, 120, 0);
  lv_obj_set_align(l_cam, LV_ALIGN_CENTER);
  lv_label_set_text(l_cam, "Camera");
  lv_obj_add_flag(cam_btn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(cam_btn, activate_scr, LV_EVENT_CLICKED, cam_scr);

  // Adding a button for the distance menu to the home screen
  lv_obj_align(dist_btn, LV_ALIGN_CENTER, 120, -80);
  lv_obj_set_align(l_dist, LV_ALIGN_CENTER);
  lv_label_set_text(l_dist, "Calc Distance");
  lv_obj_add_flag(dist_btn, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(dist_btn, activate_scr, LV_EVENT_CLICKED, dist_scr);

  // Adding a label to the settings screen
  lv_obj_set_align(l_test, LV_ALIGN_CENTER);

  // Adding the home button to the settings screen
  lv_obj_align(home_stg, LV_ALIGN_TOP_LEFT, 0, 0);
  lv_img_set_src(home_stg, "S:images/home_icon.png");
  lv_obj_add_flag(home_stg, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(home_stg, activate_scr, LV_EVENT_CLICKED, home_scr);

  // Adding the home button to the picture screen
  lv_obj_align(home_pic, LV_ALIGN_TOP_LEFT, 0, 0);
  lv_img_set_src(home_pic, "S:images/home_icon.png");
  lv_obj_add_flag(home_pic, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(home_pic, activate_scr, LV_EVENT_CLICKED, home_scr);

  // Adding the home button to the radio screen
  lv_obj_align(home_radio, LV_ALIGN_TOP_LEFT, 0, 0);
  lv_img_set_src(home_radio, "S:images/home_icon.png");
  lv_obj_add_flag(home_radio, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(home_radio, activate_scr, LV_EVENT_CLICKED, home_scr);

  // Adding the home button to the camera screen
  lv_obj_align(home_cam, LV_ALIGN_TOP_LEFT, 0, 0);
  lv_img_set_src(home_cam, "S:images/home_icon.png");
  lv_obj_add_flag(home_cam, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(home_cam, activate_scr, LV_EVENT_CLICKED, home_scr);

  // Adding the home button to the distance screen
  lv_obj_align(home_dist, LV_ALIGN_TOP_LEFT, 0, 0);
  lv_img_set_src(home_dist, "S:images/home_icon.png");
  lv_obj_add_flag(home_dist, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(home_dist, activate_scr, LV_EVENT_CLICKED, home_scr);

  lv_scr_load(boot_scr);

  Serial.println("Setup done");
}

void loop() {
  lv_timer_handler(); /* let the GUI do its work */
  delay(1);
}