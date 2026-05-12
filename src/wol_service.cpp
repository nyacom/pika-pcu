#include "wol_service.h"

#include <WiFiUdp.h>

#include "config_store.h"

namespace WolService {
namespace {

WiFiUDP gUdp;
uint16_t gPort = 9;
uint16_t gShortPulseMs = 200;
uint8_t gTargetMac[6] = {0};
String gTargetMacText;
LogFn gLog = nullptr;
PulseFn gPulse = nullptr;

void logLine(const String& msg) {
  if (gLog != nullptr) {
    gLog(msg);
  }
}

bool isMagicPacketForTarget(const uint8_t* packet, int len) {
  if (len < 102) {
    return false;
  }

  for (int i = 0; i < 6; i++) {
    if (packet[i] != 0xFF) {
      return false;
    }
  }

  for (int block = 0; block < 16; block++) {
    int offset = 6 + (block * 6);
    for (int i = 0; i < 6; i++) {
      if (packet[offset + i] != gTargetMac[i]) {
        return false;
      }
    }
  }

  return true;
}

}  // namespace

bool setTargetMac(const String& targetMac) {
  uint8_t parsed[6];
  if (!ConfigStore::parseMacAddress(targetMac, parsed)) {
    return false;
  }

  memcpy(gTargetMac, parsed, sizeof(gTargetMac));
  gTargetMacText = ConfigStore::formatMacBytes(gTargetMac);
  return true;
}

bool begin(uint16_t port, const String& targetMac, uint16_t shortPulseMs, LogFn logger, PulseFn pulse) {
  gPort = port;
  gShortPulseMs = shortPulseMs;
  gLog = logger;
  gPulse = pulse;

  if (!setTargetMac(targetMac)) {
    return false;
  }

  if (gUdp.begin(gPort)) {
    logLine("WoL listener started on UDP port " + String(gPort) + " for " + gTargetMacText);
    return true;
  }

  logLine("WoL listener failed to start");
  return false;
}

void setShortPulseMs(uint16_t shortPulseMs) {
  gShortPulseMs = shortPulseMs;
}

void loop() {
  int packetSize = gUdp.parsePacket();
  while (packetSize > 0) {
    uint8_t packet[128];
    int readLen = gUdp.read(packet, sizeof(packet));

    if (isMagicPacketForTarget(packet, readLen)) {
      String remote = gUdp.remoteIP().toString() + ":" + String(gUdp.remotePort());
      logLine("WoL magic packet matched from " + remote + " target=" + gTargetMacText);
      if (gPulse != nullptr && !gPulse(gShortPulseMs, "wol-short")) {
        logLine("WoL received but PS pulse is already active");
      }
    }

    packetSize = gUdp.parsePacket();
  }
}

}  // namespace WolService
