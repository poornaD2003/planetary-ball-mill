#include <Arduino.h>
#include <SPI.h>

#include "buzzer.h"
#include "config.h"
#include "pins.h"
#include "rpm_sensor.h"
#include "ui_hmi.h"

namespace {
RpmSensor rpmSensor;
uint32_t lastAdcReadMs = 0;
uint32_t lastTelemetryMs = 0;
uint16_t rIsAdc = 0;
uint16_t lIsAdc = 0;
}

void setup() {
  Serial.begin(Config::serialBaud);

  // Keep the permanently enabled BTS7960B inputs at zero. This firmware does
  // not implement motor operation; hardware safety remains independent.
  pinMode(PIN_RPWM, OUTPUT);
  pinMode(PIN_LPWM, OUTPUT);
  digitalWrite(PIN_RPWM, LOW);
  digitalWrite(PIN_LPWM, LOW);

  pinMode(PIN_TFT_CS, OUTPUT);
  pinMode(PIN_TOUCH_CS, OUTPUT);
  pinMode(PIN_SD_CS, OUTPUT);
  digitalWrite(PIN_TFT_CS, HIGH);
  digitalWrite(PIN_TOUCH_CS, HIGH);
  digitalWrite(PIN_SD_CS, HIGH);

  pinMode(PIN_R_IS, INPUT);
  pinMode(PIN_L_IS, INPUT);
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI);
  Buzzer::begin();
  rpmSensor.begin();
  UiHmi::begin();
  Serial.println("Ball Mill HMI ready; motor outputs are locked LOW.");
  Serial.println(
      "state,dir,rpm,target_rpm,r_is_adc,l_is_adc,pwm,elapsed_s");
}

void loop() {
  const uint32_t nowMs = millis();
  rpmSensor.update(nowMs);

  if (static_cast<uint32_t>(nowMs - lastAdcReadMs) >= 100) {
    lastAdcReadMs = nowMs;
    rIsAdc = static_cast<uint16_t>(analogRead(PIN_R_IS));
    lIsAdc = static_cast<uint16_t>(analogRead(PIN_L_IS));
  }

  Buzzer::update(nowMs);
  UiHmi::update(nowMs, rpmSensor.rpm(), rIsAdc, lIsAdc);

  if (static_cast<uint32_t>(nowMs - lastTelemetryMs) >=
      Config::telemetryIntervalMs) {
    lastTelemetryMs = nowMs;
    Serial.printf("IO_LOCKED,NA,%u,%d,%u,%u,0,0\n", rpmSensor.rpm(),
                  UiHmi::targetRpm(), rIsAdc, lIsAdc);
  }
}
