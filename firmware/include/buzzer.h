#pragma once

#include <stdint.h>

namespace Buzzer {
void begin();
void request(uint8_t beeps, uint16_t onMs, uint16_t offMs);
void update(uint32_t nowMs);
}  // namespace Buzzer
