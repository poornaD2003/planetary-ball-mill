#pragma once

#include <stdint.h>

class RpmSensor {
 public:
  void begin();
  void update(uint32_t nowMs);
  uint16_t rpm() const;
};
