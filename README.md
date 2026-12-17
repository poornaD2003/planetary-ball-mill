# Planetary Ball Mill

An automated, small-scale laboratory planetary ball mill project.

## Project goal
Develop a guarded physical prototype with ESP32-based monitoring and control, plus a Blender-based digital-twin visualization.

## Subsystems
1. Mechanical design
2. Electronics and sensors
3. ESP32 firmware
4. Python monitoring dashboard
5. Blender / Science Blocks integration

## Repository structure
- `firmware/` – ESP32 firmware starter
- `hardware/` – circuit diagrams, PCB files and bill of materials
- `mechanical/` – CAD models, Blender scenes and drawings
- `software/` – monitoring dashboard and simulation integration
- `docs/` – design and test documentation
- `tests/` – test plans and validation records

## Development status
Planning / initial scaffold. Placeholder files are not implemented machine-control software.

## Safety
This repository is not a certified machine design. Do not operate a motor or rotating assembly based on placeholder code. Use manufacturer-rated jars and components, suitable guarding, an independently wired emergency stop and guard interlock, and a qualified engineering review. Validate all speed, torque, stress, vibration and thermal limits before powered testing.

## Getting started
See `docs/development_plan.md` and `docs/safety_requirements.md`.
