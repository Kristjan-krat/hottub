#pragma once
#define USER_SETUP_ID 1234

// ---- Driver ----
#define ST7796_DRIVER    // try this first
#define TFT_RGB_ORDER TFT_BGR

// ---- Pin mapping: replace GPIOxx with your schematic values ----
#define TFT_MOSI  GPIOxx
#define TFT_MISO  GPIOyy
#define TFT_SCLK  GPIOzz
#define TFT_CS    GPIOa
#define TFT_DC    GPIOb
#define TFT_RST   GPIOc
#define TFT_BL    GPIOD    // optional backlight

// ---- SPI frequencies ----
#define SPI_FREQUENCY       40000000
#define SPI_READ_FREQUENCY  16000000
#define SPI_TOUCH_FREQUENCY 2500000
