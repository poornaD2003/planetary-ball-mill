# Planetary Ball Mill Hardware and Firmware Specification

This document records the supplied hardware layout and firmware requirements for
the ESP32-S3-controlled twin-jar planetary ball mill. It is a design reference,
not a validated or certified machine design.

## 1. System overview

- **Application:** Small-scale planetary ball mill prototype for nanoparticle
  work, with two steel jars and an approximate 100–200 g load.
- **Motor:** 12 V DC automotive windshield-wiper motor, with the internal worm
  gearbox removed. The stated raw armature speed is approximately
  2,000–3,000 RPM.
- **Transmission:** Belt and pulley reduction of approximately 5:1. The stated
  driven-axis target is 300–900 RPM, centered near 500 RPM. Belt slip is
  intended to provide mechanical overload protection.
- **Control:** Bidirectional motor operation with PWM speed control, driven-axis
  RPM measurement, overcurrent/jam detection, audible fault alerts, and a
  touchscreen dashboard.

## 2. Power distribution

### 2.1 Main 12 V input

`TB3` is the two-pin main power input for a 12 V DC supply rated 15–20 A
(recommended) or a 12 V lead-acid battery.

- `12V+` feeds BTS7960B `B+` (pin 10) and LM2596 `IN+`.
- `12V-` feeds BTS7960B `B-` (pin 9), LM2596 `IN-`, and common ground.

### 2.2 5 V rail — LM2596 (`U8`)

- Connect LM2596 `IN+`/`IN-` to the 12 V input.
- Adjust LM2596 `OUT+` to exactly 5.0 V before connecting the load.
- `OUT+` (net `5`) supplies ESP32-S3 `5V0` (pin 21) and AMS1117-3.3 input
  (pin 3).
- `OUT-` connects to common ground.

### 2.3 External 3.3 V rail — AMS1117-3.3 (`U3`)

- Input: regulated 5.0 V from LM2596 `OUT+`, not 12 V.
- Ground: common ground at `ADJ/GND` (pin 1).
- Output: `VOUT` (pin 4) tied to `OUTPUT` (pin 2), forming the external `3.3`
  rail.
- The external `3.3` rail supplies BTS7960B logic/enable pins, TFT power and
  backlight, Hall sensor power, and the buzzer positive terminal as detailed
  below.
- **Isolation:** Do not connect this external regulator output directly to the
  ESP32-S3 module's onboard `3V3` pins (pins 1 and 2).

### 2.4 Common ground

All grounds share the PCB `GND` plane (`G`). This includes TB3 negative,
LM2596 `IN-` and `OUT-`, AMS1117 `ADJ/GND`, ESP32-S3 GND pins 22, 23, 24, and
44, BTS7960B `B-` and `GND`, ILI9341 GND, KY-003 GND, and Q1 emitter.

## 3. Controller and electrical limits

- **Controller:** ESP32-S3-DEVKITM-1 N16R8 (`U14`), 44-pin DevKit symbol.
- **Logic:** 3.3 V GPIO.
- **Absolute interface rule:** GPIO and ADC inputs must not be exposed to more
  than 3.3 V. In particular, verify BTS7960B `R_IS` and `L_IS` voltages remain
  at or below 3.3 V during stall and heavy-load conditions; add suitable
  interface conditioning if required by the actual module.
- Keep the hardware-independent emergency-stop and guard-interlock chain
  independent of the ESP32. Firmware is not a substitute for these protections.

## 4. ESP32-S3 pin map

Do not reassign these GPIOs without an explicit design change.

| ESP32-S3 pin | GPIO | Connected device and pin | Net | Direction / purpose |
|---|---:|---|---|---|
| 21 | — | LM2596 `OUT+` | `5` | Regulated 5.0 V input to ESP32-S3 |
| 22, 23, 24, 44 | — | Common ground | `G` / `GND` | Shared ground |
| 1, 2 | — | Onboard 3.3 V pins; not connected to external U3 output | — | Keep isolated from external 3.3 V rail |
| 4 | GPIO4 | BTS7960B `RPWM` (pin 1) | — | Output PWM, forward |
| 5 | GPIO5 | BTS7960B `LPWM` (pin 2) | — | Output PWM, reverse |
| 6 | GPIO6 | BTS7960B `R_IS` (pin 5) | — | ADC1 input, forward current sense |
| 7 | GPIO7 | BTS7960B `L_IS` (pin 6) | — | ADC1 input, reverse current sense |
| 8 | GPIO15 | KY-003 `SIG` / `DO` | `m_in` | Interrupt input, Hall RPM pulse |
| 9 | GPIO16 | R1 (1 kΩ) to Q1 base | `b_in` | Output, active buzzer control (`HIGH` = on) |
| 10 | GPIO17 | ILI9341/microSD `SD_CS` (pin 15) | `sd_cs` | Output, microSD chip select (active LOW) |
| 41 | GPIO1 | ILI9341 `CS` (pin 3) | `cs` | Output, TFT chip select (active LOW) |
| 40 | GPIO2 | ILI9341 `RESET` (pin 4) | `reset` | Output, TFT reset |
| 20 | GPIO14 | ILI9341 `D/C` (pin 5) | `dc` | Output, display data/command |
| 17 | GPIO11 | ILI9341 `SDI(MOSI)` (pin 6), touch `T_DIN` (pin 12), SD `SD_MOSI` (pin 16) | `sdi` | Shared SPI MOSI |
| 18 | GPIO12 | ILI9341 `SCK` (pin 7), touch `T_CLK` (pin 10), SD `SD_SCK` (pin 18) | `sck` | Shared SPI clock |
| 19 | GPIO13 | ILI9341 `SDO(MISO)` (pin 9), touch `T_DO` (pin 13), SD `SD_MISO` (pin 17) | `sdo` | Shared SPI MISO |
| 27 | GPIO21 | ILI9341 touch `T_CS` (pin 11) | `t_cs` | Output, touch chip select (active LOW) |

## 5. Peripheral wiring

### 5.1 BTS7960B motor driver (`M2`)

- `R_EN` (pin 3), `L_EN` (pin 4), and logic `VCC` (pin 7) connect to external
  `3.3`.
- The driver is permanently enabled; firmware controls direction and stop via
  RPWM/LPWM only.
- `B+` (pin 10) and `B-` (pin 9) connect to the 12 V supply.
- `M+` (pin 11) and `M-` (pin 12) connect to the 12 V motor (`M1`).
- `R_IS` (pin 5) and `L_IS` (pin 6) connect to GPIO6 and GPIO7, respectively.
- Driver `GND` (pin 8) connects to common ground.

### 5.2 ILI9341 TFT, touch, and microSD

- TFT `VCC` (pin 1) and `LED` backlight (pin 8) connect to external `3.3`;
  TFT `GND` (pin 2) connects to common ground.
- TFT, touch controller, and microSD share SPI MOSI, SCK, and MISO as shown in
  the pin map.
- Use separate chip selects: TFT `CS` on GPIO1, touch `T_CS` on GPIO21, and SD
  `SD_CS` on GPIO17. `T_IRQ` (pin 14) is intentionally unconnected because
  touch is polled over SPI.
- Initialize all three chip-select pins as outputs and set them HIGH before
  starting SPI transactions.

### 5.3 KY-003 Hall sensor

- Sensor `VCC` connects to external `3.3`; sensor `GND` to common ground.
- Sensor `SIG`/`DO` connects to GPIO15 (`m_in`).
- A magnet on the driven pulley provides the RPM pulse.

### 5.4 Discrete active-buzzer driver

- GPIO16 (`b_in`) connects through R1 (1 kΩ) to Q1 (2N2222) base.
- Q1 emitter connects to common ground.
- Q1 collector connects to buzzer negative and D1 (1N4007) anode.
- Buzzer positive and D1 cathode (striped end) connect to external `3.3`.
- If a 5 V-only active buzzer is fitted, connect its positive terminal to the
  `5` rail instead.

## 6. Firmware behavior requirements

### 6.1 PWM and direction changes

- Drive GPIO4/GPIO5 using ESP32 Arduino LEDC or ESP32-S3-core-compatible
  `analogWrite`.
- Use a PWM frequency in the 5–20 kHz range and 8-bit duty values (0–255).
- Never command both RPWM and LPWM to a non-zero duty at the same time.
- Before reversing, set both PWM outputs to zero and observe a 200–500 ms
  stopped dead-time.

### 6.2 Current monitoring and jam response

- While running forward, read `analogRead(6)`; while running in reverse, read
  `analogRead(7)`.
- Compare the active direction's reading to a configurable `JAM_THRESHOLD`
  and require a short debounce interval to ignore brief startup inrush.
- On a confirmed overcurrent/jam fault: immediately set both PWM outputs to
  zero, start the non-blocking buzzer alert, show a fault warning on the TFT,
  and remain stopped until touchscreen reset.
- The threshold, debounce interval, ADC scaling, and safe operating limits must
  be established and validated for the actual motor driver and sensor circuitry;
  no numeric values are specified here.

### 6.3 RPM measurement

- Attach a hardware interrupt to GPIO15 using an `IRAM_ATTR` ISR on the
  selected `FALLING` or `RISING` edge.
- Apply a microsecond-based minimum pulse interval in the ISR to reject
  vibration/electrical-noise pulses.
- Calculate and refresh RPM periodically using `millis()`, typically every
  500–1,000 ms.
- Determine and configure the actual pulses-per-revolution value for the
  installed magnet/sensor arrangement before relying on reported RPM.

### 6.4 Shared SPI initialization

- Initialize the bus explicitly as `SPI.begin(12, 13, 11)` (SCK=12, MISO=13,
  MOSI=11).
- Set GPIO1, GPIO21, and GPIO17 to OUTPUT and HIGH before starting SPI.
- Use a conservative SPI clock, approximately 4–10 MHz, for display, touch,
  and SD compatibility.

### 6.5 Buzzer timing

- Control the active buzzer with `digitalWrite(16, HIGH/LOW)`.
- Implement beep-beep timing with non-blocking `millis()` state updates so
  RPM counting and fault monitoring continue uninterrupted.

### 6.6 Display libraries

Use ESP32-S3-compatible libraries, for example `TFT_eSPI`, or
`Adafruit_ILI9341` with `XPT2046_Touchscreen` and `SD`. Keep pin definitions
explicit in firmware comments/configuration and consistent with this document.

## 7. Items to validate before powered operation

- Confirm the exact ESP32-S3-DEVKITM-1 N16R8 board selection and pin numbering
  in the firmware build configuration. The current starter
  `platformio.ini` uses the generic `esp32dev` board setting and must not be
  treated as confirmation of the specified hardware.
- Measure the LM2596 output at 5.0 V before connecting the ESP32 or AMS1117.
- Verify AMS1117 output and regulator thermal behavior under the actual
  peripheral load.
- Verify GPIO6/GPIO7 current-sense voltages never exceed 3.3 V, including
  stall/fault testing performed with suitable independent protections.
- Establish current trip threshold/debounce, Hall pulses per revolution, and
  permissible speed limits from measured hardware behavior.
- Validate the driver, motor, wiring, fuse/current protection, thermal limits,
  and mechanical guarding before powered operation.
- Provide a hardwired emergency stop and guard interlock; do not rely on
  firmware or belt slip as the sole machine-safety protection.

## 8. Safety status

This repository is a development scaffold, not a certified machine design.
The firmware starter intentionally does not command or enable a motor. Do not
operate a motor or rotating assembly based on placeholder code. Use
manufacturer-rated jars and components, suitable guarding, an independently
wired emergency stop and guard interlock, and qualified engineering review.
Validate speed, torque, stress, vibration, and thermal limits before powered
testing.

## 9. TFT touchscreen HMI specification

### 9.1 Display and visual design

- **Display:** 2.4-inch ILI9341 SPI TFT, 320 × 240 pixels, landscape
  (`setRotation(1)` or `3`).
- **Touch:** XPT2046 resistive touch controller, polled over the shared SPI bus;
  `T_IRQ` remains unconnected.
- **Theme:** dark industrial HMI titled `BALL MILL PRO`.
- **RGB565 palette:**

| Purpose | RGB hex | RGB565 |
|---|---|---:|
| Background | `#0B1220` | `0x0844` |
| Card fill | `#162032` | `0x1104` |
| Card border | `#2B3B55` | `0x2B8A` |
| Primary text | `#FFFFFF` | `0xFFFF` |
| Secondary text | `#94A3B8` | `0x9517` |
| Accent / RPM | `#00E5FF` | `0x073F` |
| Running / safe | `#00E676` | `0x072E` |
| Warning / timer | `#FFB300` | `0xFD80` |
| Fault / stop | `#FF1744` | `0xF8A8` |
| Direction | `#0091EA` | `0x049D` |

### 9.2 Home dashboard

- Header: `BALL MILL PRO` at left and a status badge at right. A production
  status design may use STOPPED (gray), RUNNING (green), PAUSED (amber), and
  JAM FAULT (red).
- Left area: circular driven-axis RPM gauge using the GPIO15 Hall reading,
  large numeric RPM, `RPM` label, and `TARGET: <targetRPM> RPM`.
- Right top card: motor current and a load bar. If current calibration is not
  available, show raw `R_IS`/`L_IS` ADC counts and clearly label them as raw
  counts, not amperes.
- Right lower card: elapsed and total runtime in `HH:MM:SS / HH:MM:SS`.
- Bottom controls: START, STOP, direction, and SETTINGS. The specified design
  uses green, red, blue, and amber respectively.
- Target layout areas: header y=0–34; gauge x=10–150, y=42–180; metric cards
  x=162–310, y=42–180; controls y=190–232.

### 9.3 Settings screen

- Header contains BACK and SETTINGS controls.
- Four parameter rows:
  - Target RPM: 100–900 RPM, 25 RPM step.
  - Run time: 5–240 minutes, 5-minute step.
  - Current limit: 1.0–15.0 A, 0.5 A step. This value must not be used as an
    ADC trip threshold until the actual `R_IS`/`L_IS` transfer function has
    been measured and calibrated.
  - Auto reverse: ON/OFF.
- Factory defaults: 500 RPM, 30 minutes, 8.0 A, auto reverse ON.
- DEFAULTS restores the in-memory values; SAVE persists values to ESP32 NVS
  using `Preferences`, gives a short confirmation beep, and returns to HOME.
- Optional configuration/session logging may use microSD on `SD_CS=GPIO17`.
  This implementation does not initialize or write to the SD card.

### 9.4 Jam fault presentation

The production HMI design calls for an immediate full-width red
`JAM DETECTED! MOTOR STOPPED` banner, peak current indication, non-blocking
beep-beep alarm, and a single RESET FAULT button after a confirmed
overcurrent/jam event. Proposed debounce is 150 ms; startup blanking is
approximately 300–500 ms, with 150 ms also provided as an example fault
debounce in the UI request.

**This behavior is a design requirement only and is not activated by the
current firmware.** A numeric current threshold, calibrated ADC-to-amp
conversion, and validated hardware safety design are not supplied. The UI
must not report an uncalibrated ADC count as current or claim that a reset
button makes the machine safe.

### 9.5 Touch and rendering rules

- Use a `TouchButton` value with x/y/width/height/label/color to keep hit areas
  and presentation together.
- Poll touch at approximately 40–60 ms; debounce accepted presses for 200 ms.
- Refresh live data at approximately 100–250 ms, use partial redraws, and keep
  all application timing non-blocking (no `delay()` in `loop()`).
- Touch raw-coordinate limits are installation-specific and must be calibrated
  on the assembled screen. The current firmware values are provisional.
- Keep SPI pin assignments fixed at SCK=12, MISO=13, MOSI=11, TFT CS=1,
  D/C=14, RESET=2, touch CS=21, SD CS=17. Only one SPI device may have CS low
  during its transaction.

## 10. Firmware architecture and measured-data rules

The intended modular source layout is:

- `include/pins.h`: fixed ESP32-S3 GPIO assignments.
- `include/config.h`: defaults, timing, display and sensor calibration values.
- `src/main.cpp`: non-blocking initialization, sampling, and scheduling.
- `src/rpm_sensor.cpp`: Hall ISR, pulse debounce, RPM window, and zero-speed
  timeout.
- `src/ui_hmi.cpp`: dashboard/settings drawing, touch hit-testing, and HMI
  state.
- `src/storage_log.cpp`: NVS settings persistence; optional SD logging is
  separate and not currently enabled.
- `src/buzzer.cpp`: non-blocking buzzer pattern state machine.

### 10.1 Current implementation boundary

The current firmware is a **non-actuating HMI and sensor-display build**:

- GPIO4 and GPIO5 are configured LOW at setup; there is no PWM, motor
  controller, soft-start, direction reversal, timer-driven run, or auto-reverse
  implementation.
- START and STOP touchscreen controls report that the motor output is locked
  or not enabled. The direction control is display-only.
- GPIO15 RPM is displayed using the measured interval between Hall pulses,
  refreshed every 500 ms, with a 2 s no-pulse timeout and an assumed one pulse
  per revolution; the sensor/magnet arrangement must be verified before
  trusting RPM.
- GPIO6/GPIO7 values are displayed as raw ADC counts only. There is no
  ampere conversion, current bar, current threshold, jam detection, or fault
  reset implementation.
- The target RPM, duration, current-limit preference, and auto-reverse
  preference can be edited and stored in NVS. Stored run settings do not
  start or control the motor.
- The buzzer is used for a short settings-save confirmation only; no
  continuous jam alarm is enabled.
- SD card logging and runtime/timer completion are not implemented.

This boundary is deliberate: the project's safety requirements keep hazardous
motion and the independent E-stop/guard-interlock chain outside firmware
control. For HMI commissioning, disconnect motor power and keep the assembly
guarded. A GPIO set LOW in `setup()` does not guarantee a safe output during
reset or before firmware initialization. The permanently enabled driver must
be reviewed for startup/reset behavior by a qualified electrical engineer.

### 10.2 Platform and peripheral configuration

- PlatformIO target: `esp32-s3-devkitm-1`, configured for 16 MB flash and
  octal PSRAM. PlatformIO's generic board manifest reports 8 MB by default;
  this project overrides upload flash size to 16 MB and selects the 16 MB
  partition table for the specified N16R8 variant.
- Arduino ESP32 core 3.x LEDC API is the planned PWM API only for a separately
  reviewed future drive implementation.
- Display library: TFT_eSPI with local setup in `include/tft_setup.h`;
  touch library: XPT2046_Touchscreen (PlatformIO registry version
  `0.0.0-alpha+sha.26b691b2c8`).
- Shared SPI is initialized explicitly with `SPI.begin(12, 13, 11)` after
  setting all three CS lines HIGH.
- ADC readings use 12-bit resolution and 11 dB attenuation. GPIO6/GPIO7 must
  still be verified electrically to remain within 3.3 V.
- Serial telemetry is CSV at 115200 baud. ADC columns are explicitly raw
  counts; no current value in amperes is emitted.
- A separate PlatformIO `wokwi` environment compiles simulation-only serial
  shortcuts for navigating the HMI. These do not alter GPIO assignments or
  enable motor outputs.

## 11. Calibration and commissioning checklist

Do not perform powered motor tests from this scaffold. Any later commissioning
requires an approved safety plan, suitable guarding, independent emergency
stop and guard interlock, and qualified review.

1. With the motor supply disconnected, measure the LM2596 output and adjust to
   5.0 V before connecting the controller/regulator loads.
2. Verify AMS1117 3.3 V output and temperature under the intended peripheral
   load.
3. Before connecting GPIO6/GPIO7, verify `R_IS`/`L_IS` electrical levels with a
   suitable meter and interface circuit; never allow a GPIO input above 3.3 V.
4. Calibrate touch coordinates on the installed display and update the
   provisional raw bounds in `include/config.h`.
5. Compare Hall RPM against a suitable independent tachometer over the
   intended sensing range; confirm one pulse per revolution and noise rejection.
6. Only after qualified review and controlled, guarded testing may current
   sense be characterized and an ADC-to-current calibration and trip threshold
   be developed. Do not tune a jam threshold by deliberately stalling an
   unprotected motor.

## 12. Documentation maintenance

Treat this file as the canonical firmware/hardware specification. When a
future firmware or hardware change is made, update the relevant requirement,
pin map, implementation status, and validation notes here in the same change.
Clearly distinguish measured/implemented behavior from proposed or
uncalibrated behavior.

## 13. Validation status

- **Build:** PlatformIO build succeeded for `esp32-s3-devkitm-1` with Arduino
  framework, 16 MB upload flash setting, 16 MB partition table, and the
  configured N16R8 octal-PSRAM memory type.
- **Hardware:** Not tested on the physical board, display, touch panel, sensor,
  motor, or power rails.
- **Wokwi:** The project includes a virtual ESP32-S3 and ILI9341 dashboard
  preview. The `wokwi` PlatformIO environment builds successfully and
  `diagram.json` parses as valid JSON. The simulator was not launched in this
  environment. XPT2046 touch input is not modeled; serial shortcuts provide
  HMI navigation in the `wokwi` build only.
- **Upload readiness:** A successful compile does not validate the physical
  module variant, touch calibration, pin electrical levels, or machine safety.
  Confirm the actual board is N16R8 and keep motor power disconnected during
  initial HMI upload/commissioning.
