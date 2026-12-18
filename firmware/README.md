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

## Visual preview with Wokwi

The Wokwi project previews the dashboard on a virtual ILI9341. The simulator
does not model the XPT2046 touch controller, so the `wokwi` PlatformIO
environment accepts serial shortcuts for the settings screen:

1. Build the simulator image from this directory with `pio run -e wokwi`.
2. Open `firmware/` in VS Code with the Wokwi extension installed and start
   the simulator.
3. Use its serial monitor at 115200 baud: `s` opens settings, `b` returns
   home, `+`/`-` adjust target RPM, `t` toggles auto reverse, `d` restores
   defaults, and `v` saves.

These shortcuts are compiled only into the `wokwi` environment. The virtual
board is an ESP32-S3-DevKitC-1 substitute; it does not verify the physical
DevKitM-1 N16R8, touchscreen calibration, wiring, electrical behavior, or
machine safety. Motor power and actuation remain out of scope.

Keep the canonical specification updated in the same change whenever firmware
behavior, hardware mappings, dependencies, or validation results change.

Before any powered motor operation, finalize and review the mechanical and
electrical design, provide an independent hardwired emergency-stop and
guard-interlock chain, and define validated operating/fault limits. Never rely
on the ESP32 as the only safety mechanism. Disconnect motor power during HMI
commissioning; GPIOs may not be at their configured level during reset or
before firmware initialization.
