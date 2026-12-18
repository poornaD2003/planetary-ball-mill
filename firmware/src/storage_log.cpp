#include "storage_log.h"

#include <Preferences.h>

#include "config.h"

namespace {
Preferences preferences;

int clampInt(int value, int minimum, int maximum) {
  if (value < minimum) return minimum;
  if (value > maximum) return maximum;
  return value;
}

float clampFloat(float value, float minimum, float maximum) {
  if (value < minimum) return minimum;
  if (value > maximum) return maximum;
  return value;
}
}  // namespace

AppSettings defaultSettings() {
  return {Config::defaultTargetRpm, Config::defaultRunMinutes,
          Config::defaultCurrentLimitA, Config::defaultAutoReverse};
}

bool loadSettings(AppSettings& settings) {
  if (!preferences.begin("mill-ui", true)) return false;

  const AppSettings defaults = defaultSettings();
  settings.targetRpm = clampInt(
      preferences.getInt("targetRpm", defaults.targetRpm), Config::minTargetRpm,
      Config::maxTargetRpm);
  settings.runMinutes = clampInt(
      preferences.getInt("runMinutes", defaults.runMinutes),
      Config::minRunMinutes, Config::maxRunMinutes);
  settings.currentLimitA = clampFloat(
      preferences.getFloat("currentLimitA", defaults.currentLimitA),
      Config::minCurrentLimitA, Config::maxCurrentLimitA);
  settings.autoReverse =
      preferences.getBool("autoReverse", defaults.autoReverse);
  preferences.end();
  return true;
}

bool saveSettings(const AppSettings& settings) {
  if (!preferences.begin("mill-ui", false)) return false;

  const size_t rpmBytes =
      preferences.putInt("targetRpm", settings.targetRpm);
  const size_t timeBytes =
      preferences.putInt("runMinutes", settings.runMinutes);
  const size_t currentBytes =
      preferences.putFloat("currentLimitA", settings.currentLimitA);
  const size_t reverseBytes =
      preferences.putBool("autoReverse", settings.autoReverse);
  preferences.end();
  return rpmBytes == sizeof(settings.targetRpm) &&
         timeBytes == sizeof(settings.runMinutes) &&
         currentBytes == sizeof(settings.currentLimitA) && reverseBytes == 1;
}
