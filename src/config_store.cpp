#include "config_store.h"

#include <EEPROM.h>

namespace {

constexpr uint8_t kEepromMagic = 0x42;
constexpr int kEepromSize = 192;
constexpr int kSsidMaxLen = 32;
constexpr int kPassMaxLen = 63;
constexpr int kHostMaxLen = 32;
constexpr int kWolMacMaxLen = 17;

constexpr int kAddrMagic = 0;
constexpr int kAddrSsid = 1;
constexpr int kAddrPass = kAddrSsid + 1 + kSsidMaxLen;
constexpr int kAddrHost = kAddrPass + 1 + kPassMaxLen;
constexpr int kAddrPsShort = kAddrHost + 1 + kHostMaxLen;
constexpr int kAddrPsLong = kAddrPsShort + 2;
constexpr int kAddrWolMac = kAddrPsLong + 2;
constexpr int kAddrOtaEnabled = kAddrWolMac + 1 + kWolMacMaxLen;
constexpr int kAddrWifiTxPower = kAddrOtaEnabled + 1;
constexpr int kAddrPsControlMode = kAddrWifiTxPower + 1;

String readStringFromEeprom(int addr, int maxLen) {
  int len = EEPROM.read(addr);
  if (len < 0 || len > maxLen) {
    return "";
  }

  char buffer[kPassMaxLen + 1];
  for (int i = 0; i < len; i++) {
    buffer[i] = static_cast<char>(EEPROM.read(addr + 1 + i));
  }
  buffer[len] = '\0';
  return String(buffer);
}

void writeStringToEeprom(int addr, const String& value, int maxLen) {
  int len = value.length();
  if (len > maxLen) {
    len = maxLen;
  }

  EEPROM.write(addr, len);
  for (int i = 0; i < maxLen; i++) {
    uint8_t ch = 0;
    if (i < len) {
      ch = static_cast<uint8_t>(value[i]);
    }
    EEPROM.write(addr + 1 + i, ch);
  }
}

uint16_t readU16FromEeprom(int addr) {
  uint16_t low = EEPROM.read(addr);
  uint16_t high = EEPROM.read(addr + 1);
  return static_cast<uint16_t>((high << 8) | low);
}

void writeU16ToEeprom(int addr, uint16_t value) {
  EEPROM.write(addr, static_cast<uint8_t>(value & 0xFF));
  EEPROM.write(addr + 1, static_cast<uint8_t>((value >> 8) & 0xFF));
}

int hexToInt(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return 10 + (c - 'a');
  }
  if (c >= 'A' && c <= 'F') {
    return 10 + (c - 'A');
  }
  return -1;
}

}  // namespace

namespace ConfigStore {

String normalizeHostname(String value) {
  value.trim();
  value.toLowerCase();
  return value;
}

bool isValidHostnameLabel(const String& value) {
  if (value.length() == 0 || value.length() > kHostMaxLen) {
    return false;
  }

  if (value[0] == '-' || value[value.length() - 1] == '-') {
    return false;
  }

  for (size_t i = 0; i < value.length(); i++) {
    char ch = value[i];
    bool isLower = (ch >= 'a' && ch <= 'z');
    bool isDigit = (ch >= '0' && ch <= '9');
    if (!(isLower || isDigit || ch == '-')) {
      return false;
    }
  }

  return true;
}

bool isValidPulseRange(uint16_t shortMs, uint16_t longMs) {
  if (shortMs < kPsShortMinMs || shortMs > kPsShortMaxMs) {
    return false;
  }
  if (longMs < kPsLongMinMs || longMs > kPsLongMaxMs) {
    return false;
  }
  return longMs > shortMs;
}

bool parseMacAddress(const String& input, uint8_t out[6]) {
  char hexOnly[13];
  int j = 0;

  for (size_t i = 0; i < input.length(); i++) {
    char c = input[i];
    if (c == ':' || c == '-' || c == ' ') {
      continue;
    }
    if (j >= 12) {
      return false;
    }
    hexOnly[j++] = c;
  }

  if (j != 12) {
    return false;
  }

  for (int i = 0; i < 6; i++) {
    int hi = hexToInt(hexOnly[i * 2]);
    int lo = hexToInt(hexOnly[i * 2 + 1]);
    if (hi < 0 || lo < 0) {
      return false;
    }
    out[i] = static_cast<uint8_t>((hi << 4) | lo);
  }

  return true;
}

String formatMacBytes(const uint8_t mac[6]) {
  char out[18];
  snprintf(out, sizeof(out), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return String(out);
}

bool normalizeMacAddress(const String& input, String& normalized) {
  uint8_t parsed[6];
  if (!parseMacAddress(input, parsed)) {
    return false;
  }
  normalized = formatMacBytes(parsed);
  return true;
}

void load(
  PersistentConfig& config,
  const char* defaultSsid,
  const char* defaultPassword,
  const char* defaultHostname,
  const String& defaultWolMac
) {
  config.wifiSsid = defaultSsid;
  config.wifiPassword = defaultPassword;
  config.deviceHostname = defaultHostname;
  config.psShortMs = kPsShortDefaultMs;
  config.psLongMs = kPsLongDefaultMs;
  config.psControlMode = PS_MODE_MOMENTARY;
  config.wolTargetMac = defaultWolMac;
  config.otaEnabled = true;
  config.wifiTxPower = kWifiTxPowerDefault;

  EEPROM.begin(kEepromSize);
  if (EEPROM.read(kAddrMagic) != kEepromMagic) {
    return;
  }

  String savedSsid = readStringFromEeprom(kAddrSsid, kSsidMaxLen);
  String savedPassword = readStringFromEeprom(kAddrPass, kPassMaxLen);
  String savedHostname = normalizeHostname(readStringFromEeprom(kAddrHost, kHostMaxLen));
  uint16_t savedShort = readU16FromEeprom(kAddrPsShort);
  uint16_t savedLong = readU16FromEeprom(kAddrPsLong);
  String savedWolMac = readStringFromEeprom(kAddrWolMac, kWolMacMaxLen);
  uint8_t savedOtaEnabled = EEPROM.read(kAddrOtaEnabled);
  uint8_t savedWifiTxPower = EEPROM.read(kAddrWifiTxPower);
  uint8_t savedPsControlMode = EEPROM.read(kAddrPsControlMode);

  if (savedSsid.length() > 0) {
    config.wifiSsid = savedSsid;
    config.wifiPassword = savedPassword;
  }

  if (isValidHostnameLabel(savedHostname)) {
    config.deviceHostname = savedHostname;
  }

  if (isValidPulseRange(savedShort, savedLong)) {
    config.psShortMs = savedShort;
    config.psLongMs = savedLong;
  }

  String normalizedMac;
  if (savedWolMac.length() > 0 && normalizeMacAddress(savedWolMac, normalizedMac)) {
    config.wolTargetMac = normalizedMac;
  }

  if (savedOtaEnabled == 0 || savedOtaEnabled == 1) {
    config.otaEnabled = (savedOtaEnabled == 1);
  }

  if (savedWifiTxPower >= kWifiTxPowerMin && savedWifiTxPower <= kWifiTxPowerMax) {
    config.wifiTxPower = savedWifiTxPower;
  }

  if (savedPsControlMode == PS_MODE_MOMENTARY || savedPsControlMode == PS_MODE_ATX_PS_ON) {
    config.psControlMode = savedPsControlMode;
  }
}

bool saveAll(const PersistentConfig& config) {
  EEPROM.write(kAddrMagic, kEepromMagic);
  writeStringToEeprom(kAddrSsid, config.wifiSsid, kSsidMaxLen);
  writeStringToEeprom(kAddrPass, config.wifiPassword, kPassMaxLen);
  writeStringToEeprom(kAddrHost, config.deviceHostname, kHostMaxLen);
  writeU16ToEeprom(kAddrPsShort, config.psShortMs);
  writeU16ToEeprom(kAddrPsLong, config.psLongMs);
  writeStringToEeprom(kAddrWolMac, config.wolTargetMac, kWolMacMaxLen);
  EEPROM.write(kAddrOtaEnabled, config.otaEnabled ? 1 : 0);
  EEPROM.write(kAddrWifiTxPower, config.wifiTxPower);
  EEPROM.write(kAddrPsControlMode, config.psControlMode);
  return EEPROM.commit();
}

bool saveNetwork(PersistentConfig& config, const String& ssid, const String& password, const String& hostname) {
  String normalizedHost = normalizeHostname(hostname);
  if (!isValidHostnameLabel(normalizedHost)) {
    return false;
  }

  config.wifiSsid = ssid;
  config.wifiPassword = password;
  config.deviceHostname = normalizedHost;
  return saveAll(config);
}

bool savePsDurations(PersistentConfig& config, uint16_t shortMs, uint16_t longMs) {
  if (!isValidPulseRange(shortMs, longMs)) {
    return false;
  }
  config.psShortMs = shortMs;
  config.psLongMs = longMs;
  return saveAll(config);
}

bool saveWolMac(PersistentConfig& config, const String& macInput) {
  String normalized;
  if (!normalizeMacAddress(macInput, normalized)) {
    return false;
  }
  config.wolTargetMac = normalized;
  return saveAll(config);
}

bool saveOtaEnabled(PersistentConfig& config, bool enabled) {
  config.otaEnabled = enabled;
  return saveAll(config);
}

bool saveWifiTxPower(PersistentConfig& config, uint8_t txPower) {
  if (txPower > kWifiTxPowerMax) {
    return false;
  }
  config.wifiTxPower = txPower;
  return saveAll(config);
}

bool savePsControlMode(PersistentConfig& config, uint8_t mode) {
  if (mode != PS_MODE_MOMENTARY && mode != PS_MODE_ATX_PS_ON) {
    return false;
  }
  config.psControlMode = mode;
  return saveAll(config);
}

}  // namespace ConfigStore
