#pragma once

#include <stdint.h>

// ESP32-S3-DEVKITM-1 N16R8 pin mapping. Do not reassign without a hardware
// design change.
constexpr uint8_t PIN_RPWM = 4;
constexpr uint8_t PIN_LPWM = 5;
constexpr uint8_t PIN_R_IS = 6;
constexpr uint8_t PIN_L_IS = 7;
constexpr uint8_t PIN_RPM_HALL = 15;
constexpr uint8_t PIN_BUZZER = 16;
constexpr uint8_t PIN_SD_CS = 17;
constexpr uint8_t PIN_TFT_CS = 1;
constexpr uint8_t PIN_TFT_RST = 2;
constexpr uint8_t PIN_TFT_DC = 14;
constexpr uint8_t PIN_SPI_MOSI = 11;
constexpr uint8_t PIN_SPI_SCK = 12;
constexpr uint8_t PIN_SPI_MISO = 13;
constexpr uint8_t PIN_TOUCH_CS = 21;
