#include <Arduino.h>

// SAFE STARTER SCAFFOLD ONLY.
// This file intentionally does not command a motor or enable a motor driver.
// Add sensor-reading and communication code only after the hardware and
// independent safety circuit have been reviewed and tested.

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("Planetary Ball Mill firmware scaffold");
  Serial.println("Motor output is not implemented.");
}

void loop() {
  // TODO: Add validated sensor acquisition.
  // TODO: Add fault reporting and data logging.
  // TODO: Keep machine safety functions independent of this ESP32.
  delay(1000);
}
