#pragma once

#include <Arduino.h>

namespace PsControl {

using LogFn = void (*)(const String&);

void begin(
  uint8_t ctrlPin,
  uint8_t activeLevel,
  uint8_t statePin,
  uint8_t stateOnLevel,
  uint8_t mode,
  uint16_t longPressMs,
  LogFn logger
);

bool startPulse(uint16_t durationMs, const char* label);
void loop();

void setMode(uint8_t mode);
uint8_t mode();
const char* modeKey();
const char* modeText();
void setAtxLongPressMs(uint16_t longPressMs);

bool readState();
bool stateIsOn();
const char* stateText(bool isOn);
const char* stateEmoji(bool isOn);

}  // namespace PsControl
