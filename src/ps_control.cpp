#include "ps_control.h"

#include "config_store.h"

namespace PsControl {
namespace {

uint8_t gCtrlPin = 0;
uint8_t gActiveLevel = LOW;
uint8_t gIdleLevel = HIGH;
uint8_t gStatePin = 0;
uint8_t gStateOnLevel = LOW;
uint8_t gMode = PS_MODE_MOMENTARY;
LogFn gLog = nullptr;

bool gPulseActive = false;
unsigned long gPulseUntil = 0;
bool gLatchedOn = false;

bool gAtxBtnRawPressed = false;
bool gAtxBtnStablePressed = false;
unsigned long gAtxBtnLastRawChangeAt = 0;
unsigned long gAtxBtnPressedAt = 0;
bool gAtxLongHandledDuringPress = false;
uint16_t gAtxLongPressMs = 1200;

bool gStateIsOn = false;
unsigned long gLastStatePollAt = 0;

constexpr unsigned long kAtxButtonDebounceMs = 30;

void logLine(const String& msg) {
  if (gLog != nullptr) {
    gLog(msg);
  }
}

void setPsLine(bool active) {
  digitalWrite(gCtrlPin, active ? gActiveLevel : gIdleLevel);
}

bool isAtxMode() {
  return gMode == PS_MODE_ATX_PS_ON;
}

bool labelImpliesOff(const char* label) {
  if (label == nullptr) {
    return false;
  }

  String text(label);
  text.toLowerCase();
  return (text.indexOf("long") >= 0 || text.indexOf("off") >= 0);
}

void applyAtxLatch(bool turnOn, const char* reason) {
  if (turnOn == gLatchedOn) {
    return;
  }

  gLatchedOn = turnOn;
  setPsLine(gLatchedOn);
  gStateIsOn = gLatchedOn;
  logLine(String("PS latch set: ") + (gLatchedOn ? "ON" : "OFF") + " (" + String(reason == nullptr ? "atx" : reason) + ")");
}

}  // namespace

void begin(
  uint8_t ctrlPin,
  uint8_t activeLevel,
  uint8_t statePin,
  uint8_t stateOnLevel,
  uint8_t mode,
  uint16_t longPressMs,
  LogFn logger
) {
  gCtrlPin = ctrlPin;
  gActiveLevel = activeLevel;
  gIdleLevel = (activeLevel == HIGH) ? LOW : HIGH;
  gStatePin = statePin;
  gStateOnLevel = stateOnLevel;
  gMode = mode;
  gAtxLongPressMs = longPressMs;
  gLog = logger;

  pinMode(gCtrlPin, OUTPUT);
  pinMode(gStatePin, INPUT_PULLUP);

  gAtxBtnRawPressed = (digitalRead(gStatePin) == gStateOnLevel);
  gAtxBtnStablePressed = gAtxBtnRawPressed;
  gAtxBtnLastRawChangeAt = millis();
  gAtxBtnPressedAt = 0;
  gAtxLongHandledDuringPress = false;

  gLatchedOn = false;
  if (isAtxMode()) {
    setPsLine(gLatchedOn);
  } else {
    setPsLine(false);
  }

  gStateIsOn = readState();
}

bool startPulse(uint16_t durationMs, const char* label) {
  if (isAtxMode()) {
    bool targetOn = !labelImpliesOff(label);
    gPulseActive = false;
    applyAtxLatch(targetOn, label == nullptr ? "manual" : label);
    return true;
  }

  if (gPulseActive) {
    return false;
  }

  gPulseActive = true;
  gPulseUntil = millis() + durationMs;
  setPsLine(true);
  logLine(String("PS pulse start: ") + label + " (" + String(durationMs) + "ms)");
  return true;
}

bool readState() {
  if (isAtxMode()) {
    return gLatchedOn;
  }
  return digitalRead(gStatePin) == gStateOnLevel;
}

bool stateIsOn() {
  return gStateIsOn;
}

void setMode(uint8_t mode) {
  if (mode != PS_MODE_MOMENTARY && mode != PS_MODE_ATX_PS_ON) {
    return;
  }

  if (gMode == mode) {
    return;
  }

  gMode = mode;
  gPulseActive = false;

  if (isAtxMode()) {
    gAtxBtnRawPressed = (digitalRead(gStatePin) == gStateOnLevel);
    gAtxBtnStablePressed = gAtxBtnRawPressed;
    gAtxBtnLastRawChangeAt = millis();
    gAtxBtnPressedAt = 0;
    gAtxLongHandledDuringPress = false;
    gLatchedOn = false;
    setPsLine(gLatchedOn);
    gStateIsOn = gLatchedOn;
    logLine(String("PS mode changed to ") + modeText() + ", latched=" + stateText(gStateIsOn));
  } else {
    gLatchedOn = false;
    setPsLine(false);
    gStateIsOn = readState();
    logLine(String("PS mode changed to ") + modeText());
  }
}

uint8_t mode() {
  return gMode;
}

const char* modeKey() {
  return isAtxMode() ? "atx_ps_on" : "momentary";
}

const char* modeText() {
  return isAtxMode() ? "ATX PS_ON (latched)" : "Momentary switch";
}

void setAtxLongPressMs(uint16_t longPressMs) {
  gAtxLongPressMs = longPressMs;
}

const char* stateText(bool isOn) {
  return isOn ? "ON" : "OFF";
}

const char* stateEmoji(bool isOn) {
  return isOn ? "🟢" : "⚫";
}

void loop() {
  if (isAtxMode()) {
    const unsigned long now = millis();
    const bool rawPressed = (digitalRead(gStatePin) == gStateOnLevel);

    if (rawPressed != gAtxBtnRawPressed) {
      gAtxBtnRawPressed = rawPressed;
      gAtxBtnLastRawChangeAt = now;
    }

    if ((now - gAtxBtnLastRawChangeAt) >= kAtxButtonDebounceMs && gAtxBtnStablePressed != gAtxBtnRawPressed) {
      gAtxBtnStablePressed = gAtxBtnRawPressed;

      if (gAtxBtnStablePressed) {
        gAtxBtnPressedAt = now;
        gAtxLongHandledDuringPress = false;
      } else {
        if (!gAtxLongHandledDuringPress) {
          applyAtxLatch(true, "local-short");
        }
      }
    }

    if (gAtxBtnStablePressed && !gAtxLongHandledDuringPress) {
      const unsigned long heldMs = now - gAtxBtnPressedAt;
      if (heldMs >= gAtxLongPressMs) {
        applyAtxLatch(false, "local-long-hold");
        gAtxLongHandledDuringPress = true;
      }
    }

    gStateIsOn = gLatchedOn;
    return;
  }

  if (gPulseActive && static_cast<long>(millis() - gPulseUntil) >= 0) {
    setPsLine(false);
    gPulseActive = false;
    logLine("PS pulse end");
  }

  const unsigned long now = millis();
  if (now - gLastStatePollAt < 250) {
    return;
  }
  gLastStatePollAt = now;

  bool current = readState();
  if (current != gStateIsOn) {
    gStateIsOn = current;
    logLine(String("PS state changed: ") + stateText(gStateIsOn));
  }
}

}  // namespace PsControl
