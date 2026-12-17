# System architecture

Planned data flow:

Physical sensors -> ESP32 data acquisition -> serial/USB communication -> Python monitoring dashboard -> Blender visualization.

The motor drive and machine safety chain require separate, appropriately rated hardware. The ESP32 must not be the sole emergency-stop or guard-interlock mechanism.
