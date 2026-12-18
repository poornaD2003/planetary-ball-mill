#pragma once

#include "settings.h"

AppSettings defaultSettings();
bool loadSettings(AppSettings& settings);
bool saveSettings(const AppSettings& settings);
