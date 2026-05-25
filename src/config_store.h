#pragma once

#include <Arduino.h>

enum PsControlMode : uint8_t {
  PS_MODE_MOMENTARY = 0,
  PS_MODE_ATX_PS_ON = 1,
};

struct PersistentConfig {
  String wifiSsid;
  String wifiPassword;
  String deviceHostname;
  String wolTargetMac;
  uint16_t psShortMs;
  uint16_t psLongMs;
  uint8_t psControlMode;
  bool otaEnabled;
  uint8_t wifiTxPower;
};

namespace ConfigStore {

constexpr uint16_t kPsShortDefaultMs = 200;
constexpr uint16_t kPsLongDefaultMs = 4000;
constexpr uint16_t kPsShortMinMs = 50;
constexpr uint16_t kPsShortMaxMs = 2000;
constexpr uint16_t kPsLongMinMs = 500;
constexpr uint16_t kPsLongMaxMs = 10000;
constexpr uint8_t kWifiTxPowerDefault = 20;
constexpr uint8_t kWifiTxPowerMin = 0;
constexpr uint8_t kWifiTxPowerMax = 20;

String normalizeHostname(String value);
bool isValidHostnameLabel(const String& value);
bool isValidPulseRange(uint16_t shortMs, uint16_t longMs);

bool parseMacAddress(const String& input, uint8_t out[6]);
String formatMacBytes(const uint8_t mac[6]);
bool normalizeMacAddress(const String& input, String& normalized);

void load(
  PersistentConfig& config,
  const char* defaultSsid,
  const char* defaultPassword,
  const char* defaultHostname,
  const String& defaultWolMac
);

bool saveAll(const PersistentConfig& config);
bool saveNetwork(PersistentConfig& config, const String& ssid, const String& password, const String& hostname);
bool savePsDurations(PersistentConfig& config, uint16_t shortMs, uint16_t longMs);
bool saveWolMac(PersistentConfig& config, const String& macInput);
bool saveOtaEnabled(PersistentConfig& config, bool enabled);
bool saveWifiTxPower(PersistentConfig& config, uint8_t txPower);
bool savePsControlMode(PersistentConfig& config, uint8_t mode);

}  // namespace ConfigStore
