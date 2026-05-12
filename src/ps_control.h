#pragma once

#include <Arduino.h>

namespace PsControl {

using LogFn = void (*)(const String&);

void begin(
  uint8_t ctrlPin,
  uint8_t activeLevel,
  uint8_t statePin,
  uint8_t stateOnLevel,
  LogFn logger
);

bool startPulse(uint16_t durationMs, const char* label);
void loop();

bool readState();
bool stateIsOn();
const char* stateText(bool isOn);
const char* stateEmoji(bool isOn);

}  // namespace PsControl
