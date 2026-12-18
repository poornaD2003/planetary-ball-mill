# Firmware

PlatformIO / Arduino ESP32 starter scaffold.

This starter intentionally contains no motor-control or motor-enable code.
Before adding control logic:
- finalize the mechanical and electrical design;
- identify the exact motor driver and sensors;
- implement an independent, hardwired emergency-stop and guard-interlock chain;
- obtain qualified review of the safety design;
- define validated operating and fault limits.

Never rely on the ESP32 as the only safety mechanism.
