#pragma once

#include <Arduino.h>

namespace WolService {

using LogFn = void (*)(const String&);
using PulseFn = bool (*)(uint16_t durationMs, const char* label);

bool begin(uint16_t port, const String& targetMac, uint16_t shortPulseMs, LogFn logger, PulseFn pulse);
bool setTargetMac(const String& targetMac);
void setShortPulseMs(uint16_t shortPulseMs);
void loop();

}  // namespace WolService
