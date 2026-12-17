# Firmware design

## Planned responsibilities
- Read sensors.
- Report measured values to the monitoring computer.
- Record faults and operating state.
- Provide non-safety supervisory functions.

## Safety boundary
Emergency stop, guard interlock and drive isolation must be implemented with appropriately rated independent hardware and reviewed by a qualified person. Firmware must not be the only protection against hazardous motion.
