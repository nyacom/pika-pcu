#include "ps_control.h"

namespace PsControl {
namespace {

uint8_t gCtrlPin = 0;
uint8_t gActiveLevel = LOW;
uint8_t gIdleLevel = HIGH;
uint8_t gStatePin = 0;
uint8_t gStateOnLevel = LOW;
LogFn gLog = nullptr;

bool gPulseActive = false;
unsigned long gPulseUntil = 0;

bool gStateIsOn = false;
unsigned long gLastStatePollAt = 0;

void logLine(const String& msg) {
  if (gLog != nullptr) {
    gLog(msg);
  }
}

void setPsLine(bool active) {
  digitalWrite(gCtrlPin, active ? gActiveLevel : gIdleLevel);
}

}  // namespace

void begin(
  uint8_t ctrlPin,
  uint8_t activeLevel,
  uint8_t statePin,
  uint8_t stateOnLevel,
  LogFn logger
) {
  gCtrlPin = ctrlPin;
  gActiveLevel = activeLevel;
  gIdleLevel = (activeLevel == HIGH) ? LOW : HIGH;
  gStatePin = statePin;
  gStateOnLevel = stateOnLevel;
  gLog = logger;

  pinMode(gCtrlPin, OUTPUT);
  setPsLine(false);

  pinMode(gStatePin, INPUT_PULLUP);
  gStateIsOn = readState();
}

bool startPulse(uint16_t durationMs, const char* label) {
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
  return digitalRead(gStatePin) == gStateOnLevel;
}

bool stateIsOn() {
  return gStateIsOn;
}

const char* stateText(bool isOn) {
  return isOn ? "ON" : "OFF";
}

const char* stateEmoji(bool isOn) {
  return isOn ? "🟢" : "⚫";
}

void loop() {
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
