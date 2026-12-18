#include "buzzer.h"

#include <Arduino.h>

#include "pins.h"

namespace Buzzer {
namespace {
bool active = false;
bool outputHigh = false;
uint8_t remainingBeepTransitions = 0;
uint16_t beepOnMs = 0;
uint16_t beepOffMs = 0;
uint32_t nextTransitionMs = 0;
}  // namespace

void begin() {
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
}

void request(uint8_t beeps, uint16_t onMs, uint16_t offMs) {
  if (beeps == 0) return;
  beepOnMs = onMs;
  beepOffMs = offMs;
  remainingBeepTransitions = beeps - 1;
  outputHigh = true;
  active = true;
  digitalWrite(PIN_BUZZER, HIGH);
  nextTransitionMs = millis() + beepOnMs;
}

void update(uint32_t nowMs) {
  if (!active || static_cast<int32_t>(nowMs - nextTransitionMs) < 0) return;

  if (outputHigh) {
    digitalWrite(PIN_BUZZER, LOW);
    outputHigh = false;
    if (remainingBeepTransitions == 0) {
      active = false;
      return;
    }
    nextTransitionMs = nowMs + beepOffMs;
    return;
  }

  digitalWrite(PIN_BUZZER, HIGH);
  outputHigh = true;
  --remainingBeepTransitions;
  nextTransitionMs = nowMs + beepOnMs;
}
}  // namespace Buzzer
