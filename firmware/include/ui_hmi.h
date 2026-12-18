#pragma once

#include <stdint.h>

namespace UiHmi {
void begin();
void update(uint32_t nowMs, uint16_t rpm, uint16_t rIsAdc, uint16_t lIsAdc);
int targetRpm();
}  // namespace UiHmi
