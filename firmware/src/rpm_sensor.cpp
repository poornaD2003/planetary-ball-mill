#include "rpm_sensor.h"

#include <Arduino.h>

#include "config.h"
#include "pins.h"

namespace {
volatile uint32_t lastPulseUs = 0;
volatile uint32_t pulsePeriodUs = 0;
volatile bool hasPulse = false;
uint32_t lastSampleMs = 0;
uint16_t measuredRpm = 0;

void IRAM_ATTR onHallPulse() {
  const uint32_t nowUs = micros();
  if (static_cast<uint32_t>(nowUs - lastPulseUs) < Config::hallDebounceUs) {
    return;
  }
  if (hasPulse) {
    pulsePeriodUs = nowUs - lastPulseUs;
  }
  lastPulseUs = nowUs;
  hasPulse = true;
}
}  // namespace

void RpmSensor::begin() {
  pinMode(PIN_RPM_HALL, INPUT_PULLUP);
  lastSampleMs = millis();
  attachInterrupt(digitalPinToInterrupt(PIN_RPM_HALL), onHallPulse, FALLING);
}

void RpmSensor::update(uint32_t nowMs) {
  if (static_cast<uint32_t>(nowMs - lastSampleMs) >=
      Config::rpmSampleIntervalMs) {
    const uint32_t nowUs = micros();
    uint32_t periodUs;
    uint32_t mostRecentPulseUs;
    bool pulseSeen;
    noInterrupts();
    periodUs = pulsePeriodUs;
    mostRecentPulseUs = lastPulseUs;
    pulseSeen = hasPulse;
    interrupts();

    if (!pulseSeen ||
        static_cast<uint32_t>(nowUs - mostRecentPulseUs) >=
            Config::rpmTimeoutMs * 1000UL) {
      measuredRpm = 0;
    } else if (periodUs > 0) {
      const uint32_t calculated = 60000000UL /
          (periodUs * Config::hallPulsesPerRevolution);
      measuredRpm =
          calculated > UINT16_MAX ? UINT16_MAX : static_cast<uint16_t>(calculated);
    }
    lastSampleMs = nowMs;
  }
}

uint16_t RpmSensor::rpm() const { return measuredRpm; }
