# Firmware

PlatformIO / Arduino firmware for the ESP32-S3-DEVKITM-1 N16R8 HMI prototype.

- [`HARDWARE_AND_FIRMWARE_SPEC.md`](HARDWARE_AND_FIRMWARE_SPEC.md) is the
  canonical hardware pinout, power, firmware, HMI, and commissioning
  specification.
- `src/` contains the separated HMI, sensor-display, settings-storage, and
  non-blocking buzzer modules.
- The current build is **non-actuating**. It leaves GPIO4/GPIO5 LOW and does
  not implement motor drive, current-to-amp calibration, jam protection, SD
  logging, or run-time automation.

Keep the canonical specification updated in the same change whenever firmware
behavior, hardware mappings, dependencies, or validation results change.

Before any powered motor operation, finalize and review the mechanical and
electrical design, provide an independent hardwired emergency-stop and
guard-interlock chain, and define validated operating/fault limits. Never rely
on the ESP32 as the only safety mechanism. Disconnect motor power during HMI
commissioning; GPIOs may not be at their configured level during reset or
before firmware initialization.
