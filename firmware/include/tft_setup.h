#pragma once

// TFT_eSPI setup shared by the library and application translation units.
#define USER_SETUP_LOADED
#define ILI9341_DRIVER

#define TFT_MISO 13
#define TFT_MOSI 11
#define TFT_SCLK 12
#define TFT_CS 1
#define TFT_DC 14
#define TFT_RST 2
#define TOUCH_CS 21

#define SPI_FREQUENCY 8000000
#define SPI_READ_FREQUENCY 4000000
#define SPI_TOUCH_FREQUENCY 2500000

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
