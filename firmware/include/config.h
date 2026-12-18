#pragma once

#include <stdint.h>

namespace Config {
constexpr uint32_t serialBaud = 115200;
constexpr uint32_t pwmFrequencyHz = 10000;
constexpr uint8_t pwmResolutionBits = 8;

constexpr uint32_t rpmSampleIntervalMs = 500;
constexpr uint32_t rpmTimeoutMs = 2000;
constexpr uint32_t hallDebounceUs = 3000;
constexpr uint8_t hallPulsesPerRevolution = 1;

constexpr uint32_t touchPollIntervalMs = 50;
constexpr uint32_t touchDebounceMs = 200;
constexpr uint32_t uiRefreshIntervalMs = 200;
constexpr uint32_t telemetryIntervalMs = 1000;

constexpr int defaultTargetRpm = 500;
constexpr int minTargetRpm = 100;
constexpr int maxTargetRpm = 900;
constexpr int targetRpmStep = 25;

constexpr int defaultRunMinutes = 30;
constexpr int minRunMinutes = 5;
constexpr int maxRunMinutes = 240;
constexpr int runMinutesStep = 5;

constexpr float defaultCurrentLimitA = 8.0f;
constexpr float minCurrentLimitA = 1.0f;
constexpr float maxCurrentLimitA = 15.0f;
constexpr float currentLimitStepA = 0.5f;
constexpr bool defaultAutoReverse = true;

// Provisional XPT2046 raw-coordinate limits; calibrate on the assembled display.
constexpr int touchRawXMin = 250;
constexpr int touchRawXMax = 3850;
constexpr int touchRawYMin = 250;
constexpr int touchRawYMax = 3850;
}  // namespace Config
