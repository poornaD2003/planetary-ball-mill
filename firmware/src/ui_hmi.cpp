#include "ui_hmi.h"

#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "buzzer.h"
#include "config.h"
#include "pins.h"
#include "settings.h"
#include "storage_log.h"

namespace UiHmi {
namespace {
constexpr uint16_t COLOR_BACKGROUND = 0x0844;  // #0B1220
constexpr uint16_t COLOR_CARD = 0x1106;        // #162032
constexpr uint16_t COLOR_BORDER = 0x2B8A;      // #2B3B55
constexpr uint16_t COLOR_WHITE = 0xFFFF;
constexpr uint16_t COLOR_GRAY = 0x9517;        // #94A3B8
constexpr uint16_t COLOR_CYAN = 0x073F;        // #00E5FF
constexpr uint16_t COLOR_GREEN = 0x072E;       // #00E676
constexpr uint16_t COLOR_AMBER = 0xFD80;       // #FFB300
constexpr uint16_t COLOR_RED = 0xF8A8;         // #FF1744
constexpr uint16_t COLOR_BLUE = 0x049D;        // #0091EA

struct TouchButton {
  int16_t x;
  int16_t y;
  int16_t w;
  int16_t h;
  const char* label;
  uint16_t color;
};

enum class Screen : uint8_t { Home, Settings };

TFT_eSPI display;
XPT2046_Touchscreen touch(PIN_TOUCH_CS);
AppSettings settings;
Screen screen = Screen::Home;
bool reverseSelected = false;
bool touchWasDown = false;
uint32_t lastTouchPollMs = 0;
uint32_t lastAcceptedTouchMs = 0;
uint32_t lastRefreshMs = 0;
uint32_t toastUntilMs = 0;
char toastText[28] = "";
uint16_t shownRpm = UINT16_MAX;
uint16_t shownRIsAdc = UINT16_MAX;
uint16_t shownLIsAdc = UINT16_MAX;

TouchButton homeButtons[] = {
    {8, 193, 72, 39, "START", COLOR_GREEN},
    {86, 193, 72, 39, "STOP", COLOR_RED},
    {164, 193, 72, 39, "DIR:FWD", COLOR_BLUE},
    {242, 193, 70, 39, "SETTINGS", COLOR_AMBER},
};

void drawButton(const TouchButton& button, uint16_t textColor = COLOR_WHITE) {
  display.fillRoundRect(button.x, button.y, button.w, button.h, 7,
                        button.color);
  display.drawRoundRect(button.x, button.y, button.w, button.h, 7,
                        COLOR_BORDER);
  display.setTextColor(textColor, button.color);
  display.setTextDatum(MC_DATUM);
  display.drawString(button.label, button.x + button.w / 2,
                     button.y + button.h / 2,
                     strlen(button.label) > 5 ? 1 : 2);
}

bool contains(const TouchButton& button, int16_t x, int16_t y) {
  return x >= button.x && x < button.x + button.w && y >= button.y &&
         y < button.y + button.h;
}

void drawToastOverlay() {
  display.fillRoundRect(60, 85, 200, 46, 7, COLOR_CARD);
  display.drawRoundRect(60, 85, 200, 46, 7, COLOR_AMBER);
  display.setTextColor(COLOR_WHITE, COLOR_CARD);
  display.setTextDatum(MC_DATUM);
  display.drawString(toastText, 160, 108, 2);
}

void showToast(const char* message, uint32_t nowMs) {
  snprintf(toastText, sizeof(toastText), "%s", message);
  toastUntilMs = nowMs + 1800;
  drawToastOverlay();
}

void drawHeader(bool settingsScreen) {
  display.fillRect(0, 0, 320, 36, COLOR_BACKGROUND);
  display.drawFastHLine(0, 35, 320, COLOR_BORDER);
  display.setTextDatum(TL_DATUM);
  if (settingsScreen) {
    display.setTextColor(COLOR_WHITE, COLOR_BACKGROUND);
    display.drawString("< BACK", 9, 10, 2);
    display.setTextColor(COLOR_CYAN, COLOR_BACKGROUND);
    display.setTextDatum(MC_DATUM);
    display.drawString("SETTINGS", 184, 18, 2);
  } else {
    display.setTextColor(COLOR_CYAN, COLOR_BACKGROUND);
    display.drawString("BALL MILL PRO", 9, 10, 2);
    display.fillRoundRect(207, 7, 78, 23, 10, COLOR_CARD);
    display.drawRoundRect(207, 7, 78, 23, 10, COLOR_RED);
    display.setTextColor(COLOR_RED, COLOR_CARD);
    display.setTextDatum(MC_DATUM);
    display.drawString("LOCKED", 246, 19, 2);
    display.drawCircle(305, 18, 7, COLOR_GRAY);
    display.drawCircle(305, 18, 2, COLOR_GRAY);
    display.drawFastHLine(296, 18, 3, COLOR_GRAY);
    display.drawFastHLine(311, 18, 3, COLOR_GRAY);
  }
}

void drawArcTrack(int16_t cx, int16_t cy, int16_t radius, float fraction) {
  const float bounded = fraction < 0.0f ? 0.0f : (fraction > 1.0f ? 1.0f : fraction);
  for (int degree = 135; degree <= 405; degree += 2) {
    const float radians = static_cast<float>(degree) * 0.0174532925f;
    const int16_t x = cx + static_cast<int16_t>(cosf(radians) * radius);
    const int16_t y = cy + static_cast<int16_t>(sinf(radians) * radius);
    const float progress = static_cast<float>(degree - 135) / 270.0f;
    const uint16_t color = progress <= bounded ? COLOR_CYAN : COLOR_BORDER;
    display.drawPixel(x, y, color);
    display.drawPixel(x + 1, y, color);
  }
}

void drawGauge(uint16_t rpm) {
  display.fillRect(5, 39, 151, 145, COLOR_BACKGROUND);
  const int16_t cx = 81;
  const int16_t cy = 108;
  const uint16_t target = settings.targetRpm > 0
                              ? static_cast<uint16_t>(settings.targetRpm)
                              : 1;
  const float fraction = static_cast<float>(rpm) / target;
  display.drawCircle(cx, cy, 61, COLOR_BORDER);
  display.drawCircle(cx, cy, 56, COLOR_BORDER);
  drawArcTrack(cx, cy, 59, fraction);

  char value[8];
  snprintf(value, sizeof(value), "%u", rpm);
  display.setTextColor(COLOR_CYAN, COLOR_BACKGROUND);
  display.setTextDatum(MC_DATUM);
  display.drawString(value, cx, cy - 4, 4);
  display.setTextColor(COLOR_CYAN, COLOR_BACKGROUND);
  display.drawString("RPM", cx, cy + 26, 2);

  char targetText[24];
  snprintf(targetText, sizeof(targetText), "TARGET: %d RPM",
           settings.targetRpm);
  display.setTextColor(COLOR_GRAY, COLOR_BACKGROUND);
  display.drawString(targetText, cx, 176, 2);
}

void drawHomeStatic() {
  display.fillScreen(COLOR_BACKGROUND);
  drawHeader(false);

  display.fillRoundRect(162, 42, 150, 68, 8, COLOR_CARD);
  display.drawRoundRect(162, 42, 150, 68, 8, COLOR_BORDER);
  display.setTextDatum(TL_DATUM);
  display.setTextColor(COLOR_GRAY, COLOR_CARD);
  display.drawString("CURRENT", 172, 49, 2);
  display.setTextColor(COLOR_GRAY, COLOR_CARD);
  display.drawString("RAW ADC (NOT AMPS)", 172, 91, 1);

  display.fillRoundRect(162, 117, 150, 63, 8, COLOR_CARD);
  display.drawRoundRect(162, 117, 150, 63, 8, COLOR_BORDER);
  display.setTextColor(COLOR_GRAY, COLOR_CARD);
  display.drawString("TIMER", 172, 124, 2);
  display.drawFastHLine(0, 187, 320, COLOR_BORDER);

  for (const TouchButton& button : homeButtons) drawButton(button);
}

void drawCurrent(uint16_t rIsAdc, uint16_t lIsAdc) {
  display.fillRect(171, 69, 132, 20, COLOR_CARD);
  char values[24];
  snprintf(values, sizeof(values), "R:%u  L:%u", rIsAdc, lIsAdc);
  display.setTextColor(COLOR_WHITE, COLOR_CARD);
  display.setTextDatum(TL_DATUM);
  display.drawString(values, 172, 70, 2);
}

void drawTimer() {
  display.fillRect(171, 147, 132, 25, COLOR_CARD);
  char total[32];
  snprintf(total, sizeof(total), "%02d:%02d:00", settings.runMinutes / 60,
           settings.runMinutes % 60);
  char timer[64];
  snprintf(timer, sizeof(timer), "00:00:00/%s", total);
  display.setTextColor(COLOR_AMBER, COLOR_CARD);
  display.setTextDatum(TL_DATUM);
  display.drawString(timer, 172, 153, 1);
}

void drawSettingsRow(int16_t y, const char* label, const char* value,
                     bool adjustable) {
  display.fillRoundRect(10, y, 300, 31, 6, COLOR_CARD);
  display.drawRoundRect(10, y, 300, 31, 6, COLOR_BORDER);
  display.setTextDatum(TL_DATUM);
  display.setTextColor(COLOR_WHITE, COLOR_CARD);
  display.drawString(label, 18, y + 8,
                     strcmp(label, "CURRENT LIMIT (A)") == 0 ? 1 : 2);

  if (!adjustable) {
    display.fillRoundRect(245, y + 3, 58, 25, 12,
                          settings.autoReverse ? COLOR_GREEN : COLOR_BORDER);
  } else {
    display.fillRoundRect(208, y + 3, 27, 25, 5, COLOR_CYAN);
    display.fillRoundRect(273, y + 3, 27, 25, 5, COLOR_CYAN);
    display.setTextColor(COLOR_BACKGROUND, COLOR_CYAN);
    display.setTextDatum(MC_DATUM);
    display.drawString("-", 221, y + 16, 2);
    display.drawString("+", 286, y + 16, 2);
  }

  display.setTextDatum(MC_DATUM);
  display.setTextColor(adjustable ? COLOR_CYAN : COLOR_WHITE,
                       adjustable ? COLOR_CARD
                                  : (settings.autoReverse ? COLOR_GREEN
                                                          : COLOR_BORDER));
  display.drawString(value, adjustable ? 254 : 274, y + 16,
                     adjustable ? 1 : 2);
}

void drawSettings() {
  display.fillScreen(COLOR_BACKGROUND);
  drawHeader(true);
  char value[16];
  snprintf(value, sizeof(value), "%d", settings.targetRpm);
  drawSettingsRow(42, "TARGET RPM", value, true);
  snprintf(value, sizeof(value), "%d", settings.runMinutes);
  drawSettingsRow(78, "RUN TIME (MIN)", value, true);
  snprintf(value, sizeof(value), "%.1f", settings.currentLimitA);
  drawSettingsRow(114, "CURRENT LIMIT (A)", value, true);
  drawSettingsRow(150, "AUTO REVERSE", settings.autoReverse ? "ON" : "OFF",
                  false);

  const TouchButton defaults{10, 193, 145, 39, "DEFAULTS", COLOR_AMBER};
  const TouchButton save{165, 193, 145, 39, "SAVE", COLOR_GREEN};
  drawButton(defaults, COLOR_BACKGROUND);
  drawButton(save);
  display.setTextDatum(TL_DATUM);
  display.setTextColor(COLOR_GRAY, COLOR_BACKGROUND);
  display.drawString("DRIVE OUTPUTS LOCKED", 10, 178, 1);
}

void changeSettings(int16_t x, int16_t y, uint32_t nowMs) {
  if (y >= 42 && y < 73) {
    if (x >= 208 && x < 237) {
      settings.targetRpm -= Config::targetRpmStep;
    } else if (x >= 273 && x < 302) {
      settings.targetRpm += Config::targetRpmStep;
    }
    settings.targetRpm = constrain(settings.targetRpm, Config::minTargetRpm,
                                   Config::maxTargetRpm);
  } else if (y >= 78 && y < 109) {
    if (x >= 208 && x < 237) {
      settings.runMinutes -= Config::runMinutesStep;
    } else if (x >= 273 && x < 302) {
      settings.runMinutes += Config::runMinutesStep;
    }
    settings.runMinutes = constrain(settings.runMinutes, Config::minRunMinutes,
                                    Config::maxRunMinutes);
  } else if (y >= 114 && y < 145) {
    if (x >= 208 && x < 237) {
      settings.currentLimitA -= Config::currentLimitStepA;
    } else if (x >= 273 && x < 302) {
      settings.currentLimitA += Config::currentLimitStepA;
    }
    settings.currentLimitA =
        constrain(settings.currentLimitA, Config::minCurrentLimitA,
                  Config::maxCurrentLimitA);
  } else if (y >= 150 && y < 181 && x >= 235) {
    settings.autoReverse = !settings.autoReverse;
  }
  drawSettings();
  lastRefreshMs = nowMs;
}

void redrawHomeValues();

void handleTap(int16_t x, int16_t y, uint32_t nowMs) {
  if (screen == Screen::Home) {
    if (y < 36 && x >= 290) {
      screen = Screen::Settings;
      drawSettings();
    } else if (contains(homeButtons[0], x, y)) {
      showToast("MOTOR OUTPUT LOCKED", nowMs);
    } else if (contains(homeButtons[1], x, y)) {
      showToast("DRIVE NOT ENABLED", nowMs);
    } else if (contains(homeButtons[2], x, y)) {
      reverseSelected = !reverseSelected;
      homeButtons[2].label = reverseSelected ? "DIR:REV" : "DIR:FWD";
      drawHomeStatic();
      drawGauge(shownRpm == UINT16_MAX ? 0 : shownRpm);
      drawCurrent(shownRIsAdc == UINT16_MAX ? 0 : shownRIsAdc,
                  shownLIsAdc == UINT16_MAX ? 0 : shownLIsAdc);
      drawTimer();
      showToast(reverseSelected ? "REV SELECTED - LOCKED"
                                : "FWD SELECTED - LOCKED",
                nowMs);
    } else if (contains(homeButtons[3], x, y)) {
      screen = Screen::Settings;
      drawSettings();
    }
  } else {
    if (x < 75 && y < 36) {
      screen = Screen::Home;
      drawHomeStatic();
      drawGauge(shownRpm == UINT16_MAX ? 0 : shownRpm);
      drawCurrent(shownRIsAdc == UINT16_MAX ? 0 : shownRIsAdc,
                  shownLIsAdc == UINT16_MAX ? 0 : shownLIsAdc);
      drawTimer();
    } else if (y >= 193 && y <= 232 && x >= 10 && x < 155) {
      settings = defaultSettings();
      drawSettings();
      showToast("DEFAULTS RESTORED", nowMs);
    } else if (y >= 193 && y <= 232 && x >= 165 && x < 310) {
      if (saveSettings(settings)) {
        Buzzer::request(1, 80, 80);
        screen = Screen::Home;
        drawHomeStatic();
        redrawHomeValues();
        showToast("SETTINGS SAVED", nowMs);
      } else {
        Serial.println("ERROR: Preferences NVS save failed");
        showToast("SAVE FAILED", nowMs);
      }
    } else {
      changeSettings(x, y, nowMs);
    }
  }
}

bool readTouch(int16_t& x, int16_t& y) {
  if (!touch.touched()) return false;
  const TS_Point point = touch.getPoint();
  const long mappedX = map(point.x, Config::touchRawXMin,
                           Config::touchRawXMax, 0, display.width() - 1);
  const long mappedY = map(point.y, Config::touchRawYMin,
                           Config::touchRawYMax, 0, display.height() - 1);
  x = static_cast<int16_t>(constrain(mappedX, 0, display.width() - 1));
  y = static_cast<int16_t>(constrain(mappedY, 0, display.height() - 1));
  return true;
}

void pollTouch(uint32_t nowMs) {
#ifdef WOKWI_SIM
  while (Serial.available() > 0) {
    const char command = static_cast<char>(Serial.read());
    if (command == 's') {
      handleTap(277, 210, nowMs);
    } else if (command == 'b') {
      handleTap(20, 15, nowMs);
    } else if (command == '+') {
      handleTap(286, 58, nowMs);
    } else if (command == '-') {
      handleTap(221, 58, nowMs);
    } else if (command == 't') {
      handleTap(275, 165, nowMs);
    } else if (command == 'd') {
      handleTap(80, 210, nowMs);
    } else if (command == 'v') {
      handleTap(230, 210, nowMs);
    }
  }
#endif

  if (static_cast<uint32_t>(nowMs - lastTouchPollMs) <
      Config::touchPollIntervalMs) {
    return;
  }
  lastTouchPollMs = nowMs;

  int16_t x = 0;
  int16_t y = 0;
  const bool down = readTouch(x, y);
  if (down && !touchWasDown &&
      static_cast<uint32_t>(nowMs - lastAcceptedTouchMs) >=
          Config::touchDebounceMs) {
    lastAcceptedTouchMs = nowMs;
    handleTap(x, y, nowMs);
  }
  touchWasDown = down;
}

void redrawHomeValues() {
  drawGauge(shownRpm == UINT16_MAX ? 0 : shownRpm);
  drawCurrent(shownRIsAdc == UINT16_MAX ? 0 : shownRIsAdc,
              shownLIsAdc == UINT16_MAX ? 0 : shownLIsAdc);
  drawTimer();
}
}  // namespace

void begin() {
  touch.begin();
  // XPT2046_Touchscreen may initialize the default SPI pins; restore the
  // documented shared bus before TFT_eSPI configures/uses it.
  SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI);
  display.init();
  display.setRotation(1);
  touch.setRotation(1);

  if (!loadSettings(settings)) {
    settings = defaultSettings();
    Serial.println("ERROR: Preferences NVS unavailable; using defaults");
  }
  drawHomeStatic();
  drawGauge(0);
  drawCurrent(0, 0);
  drawTimer();
}

void update(uint32_t nowMs, uint16_t rpm, uint16_t rIsAdc, uint16_t lIsAdc) {
  pollTouch(nowMs);
  if (static_cast<uint32_t>(nowMs - lastRefreshMs) <
      Config::uiRefreshIntervalMs) {
    return;
  }
  lastRefreshMs = nowMs;

  if (screen == Screen::Home) {
    if (rpm != shownRpm) {
      shownRpm = rpm;
      drawGauge(rpm);
    }
    if (rIsAdc != shownRIsAdc || lIsAdc != shownLIsAdc) {
      shownRIsAdc = rIsAdc;
      shownLIsAdc = lIsAdc;
      drawCurrent(rIsAdc, lIsAdc);
    }
  }

  if (toastText[0] == '\0') return;
  if (static_cast<int32_t>(nowMs - toastUntilMs) >= 0) {
    toastText[0] = '\0';
    if (screen == Screen::Home) {
      drawHomeStatic();
      redrawHomeValues();
    } else {
      drawSettings();
    }
  }
}

int targetRpm() { return settings.targetRpm; }
}  // namespace UiHmi
