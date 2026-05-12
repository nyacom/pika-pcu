#include "web_api.h"

#include <Arduino.h>
#include <ESP8266WiFi.h>

#include "ps_control.h"
#include "web_assets.h"
#include "wol_service.h"

namespace WebApi {
namespace {

ESP8266WebServer* gServer = nullptr;
PersistentConfig* gConfig = nullptr;
bool* gApMode = nullptr;
LogFn gLog = nullptr;

void logLine(const String& msg) {
  if (gLog != nullptr) {
    gLog(msg);
  }
}

void handleRoot() {
  IPAddress currentIp = *gApMode ? WiFi.softAPIP() : WiFi.localIP();
  String html = FPSTR(INDEX_HTML_TEMPLATE);
  html.replace("{{MODE}}", *gApMode ? "AP" : "STA");
  html.replace("{{IP}}", currentIp.toString());
  html.replace("{{WIFI_SSID}}", gConfig->wifiSsid);
  html.replace("{{HOSTNAME}}", gConfig->deviceHostname);
  html.replace("{{PS_SHORT_MS}}", String(gConfig->psShortMs));
  html.replace("{{PS_LONG_MS}}", String(gConfig->psLongMs));
  html.replace("{{WOL_MAC}}", gConfig->wolTargetMac);
  html.replace("{{OTA_ENABLED}}", gConfig->otaEnabled ? "1" : "0");
  html.replace("{{OTA_ENABLED_TEXT}}", gConfig->otaEnabled ? "ON" : "OFF");
  html.replace("{{WIFI_TX_POWER}}", String(gConfig->wifiTxPower));
  html.replace("{{PS_STATE_LABEL}}", PsControl::stateText(PsControl::stateIsOn()));
  html.replace("{{PS_STATE_EMOJI}}", PsControl::stateEmoji(PsControl::stateIsOn()));
  gServer->send(200, "text/html; charset=UTF-8", html);
}

void handleOtaConfig() {
  String enabledArg = gServer->arg("enabled");
  enabledArg.trim();
  enabledArg.toLowerCase();

  bool enabled;
  if (enabledArg == "1" || enabledArg == "true" || enabledArg == "on") {
    enabled = true;
  } else if (enabledArg == "0" || enabledArg == "false" || enabledArg == "off") {
    enabled = false;
  } else {
    gServer->send(400, "application/json", "{\"ok\":false,\"message\":\"enabled must be 1/0\"}");
    return;
  }

  if (!ConfigStore::saveOtaEnabled(*gConfig, enabled)) {
    gServer->send(500, "application/json", "{\"ok\":false,\"message\":\"Failed to save OTA setting\"}");
    return;
  }

  logLine(String("OTA setting updated: ") + (gConfig->otaEnabled ? "ON" : "OFF") + ". Restarting...");
  gServer->send(200, "application/json", "{\"ok\":true,\"message\":\"Saved. Device will restart.\"}");
  delay(800);
  ESP.restart();
}

void handlePsStatus() {
  bool current = PsControl::readState();

  String body = "{\"ok\":true,\"is_on\":";
  body += current ? "true" : "false";
  body += ",\"label\":\"";
  body += PsControl::stateText(current);
  body += "\",\"emoji\":\"";
  body += PsControl::stateEmoji(current);
  body += "\"}";
  gServer->send(200, "application/json", body);
}

void handleWolConfig() {
  String newWolMac = gServer->arg("wol_mac");
  newWolMac.trim();

  if (!ConfigStore::saveWolMac(*gConfig, newWolMac) || !WolService::setTargetMac(gConfig->wolTargetMac)) {
    gServer->send(400, "application/json", "{\"ok\":false,\"message\":\"Invalid MAC format\"}");
    return;
  }

  logLine("WoL target MAC updated: " + gConfig->wolTargetMac);
  gServer->send(200, "application/json", "{\"ok\":true,\"message\":\"WoL target saved\"}");
}

void handlePsTrigger() {
  String clickType = gServer->arg("type");
  clickType.trim();
  clickType.toLowerCase();

  if (clickType != "short" && clickType != "long") {
    gServer->send(400, "application/json", "{\"ok\":false,\"message\":\"type must be short or long\"}");
    return;
  }

  uint16_t duration = (clickType == "short") ? gConfig->psShortMs : gConfig->psLongMs;
  if (!PsControl::startPulse(duration, clickType.c_str())) {
    gServer->send(409, "application/json", "{\"ok\":false,\"message\":\"PS pulse is already active\"}");
    return;
  }

  gServer->send(200, "application/json", "{\"ok\":true,\"message\":\"PS pulse started\"}");
}

void handlePsConfig() {
  String shortStr = gServer->arg("short_ms");
  String longStr = gServer->arg("long_ms");

  if (shortStr.length() == 0 || longStr.length() == 0) {
    gServer->send(400, "application/json", "{\"ok\":false,\"message\":\"short_ms and long_ms are required\"}");
    return;
  }

  uint16_t newShort = static_cast<uint16_t>(shortStr.toInt());
  uint16_t newLong = static_cast<uint16_t>(longStr.toInt());
  if (!ConfigStore::isValidPulseRange(newShort, newLong)) {
    gServer->send(400, "application/json", "{\"ok\":false,\"message\":\"Range: short 50-2000, long 500-10000, long>short\"}");
    return;
  }

  if (!ConfigStore::savePsDurations(*gConfig, newShort, newLong)) {
    gServer->send(500, "application/json", "{\"ok\":false,\"message\":\"Failed to save PS config\"}");
    return;
  }

  WolService::setShortPulseMs(gConfig->psShortMs);
  logLine("PS config updated: short=" + String(gConfig->psShortMs) + "ms long=" + String(gConfig->psLongMs) + "ms");
  gServer->send(200, "application/json", "{\"ok\":true,\"message\":\"PS config saved\"}");
}

void handleWifiTxPower() {
  String txPowerStr = gServer->arg("tx_power");
  txPowerStr.trim();

  int parsed = txPowerStr.toInt();
  if (txPowerStr.length() == 0 || parsed < ConfigStore::kWifiTxPowerMin || parsed > ConfigStore::kWifiTxPowerMax) {
    gServer->send(400, "application/json", "{\"ok\":false,\"message\":\"tx_power must be 0-20 dBm\"}");
    return;
  }

  uint8_t txPower = static_cast<uint8_t>(parsed);
  if (!ConfigStore::saveWifiTxPower(*gConfig, txPower)) {
    gServer->send(500, "application/json", "{\"ok\":false,\"message\":\"Failed to save TX power\"}");
    return;
  }

  WiFi.setOutputPower(static_cast<float>(txPower));
  logLine("Wi-Fi TX power updated: " + String(txPower) + " dBm");
  gServer->send(200, "application/json", "{\"ok\":true,\"message\":\"TX power saved and applied\"}");
}

void handleWifiConfig() {
  String newSsid = gServer->arg("ssid");
  String newPassword = gServer->arg("password");
  String newHostname = ConfigStore::normalizeHostname(gServer->arg("hostname"));
  newSsid.trim();

  String targetSsid = gConfig->wifiSsid;
  String targetPassword = gConfig->wifiPassword;

  if (newSsid.length() > 0) {
    if (newPassword.length() > 0 && newPassword.length() < 8) {
      gServer->send(400, "application/json", "{\"ok\":false,\"message\":\"Password must be 8+ chars or empty\"}");
      return;
    }
    targetSsid = newSsid;
    targetPassword = newPassword;
  } else if (newPassword.length() > 0) {
    gServer->send(400, "application/json", "{\"ok\":false,\"message\":\"To change password, set SSID too\"}");
    return;
  }

  if (!ConfigStore::isValidHostnameLabel(newHostname)) {
    gServer->send(400, "application/json", "{\"ok\":false,\"message\":\"Hostname must be 1-32 chars: a-z, 0-9, -\"}");
    return;
  }

  if (!ConfigStore::saveNetwork(*gConfig, targetSsid, targetPassword, newHostname)) {
    gServer->send(500, "application/json", "{\"ok\":false,\"message\":\"Failed to save config\"}");
    return;
  }

  logLine("Wi-Fi config updated from web UI. Restarting...");
  gServer->send(200, "application/json", "{\"ok\":true,\"message\":\"Saved. Device will restart.\"}");
  delay(800);
  ESP.restart();
}

void handleNotFound() {
  gServer->send(404, "text/plain", "404 Not Found");
}

}  // namespace

void begin(const Context& context) {
  gServer = context.server;
  gConfig = context.config;
  gApMode = context.apMode;
  gLog = context.logger;

  gServer->on("/", handleRoot);
  gServer->on("/api/wifi", HTTP_POST, handleWifiConfig);
  gServer->on("/api/wifi/txpower", HTTP_POST, handleWifiTxPower);
  gServer->on("/api/ps/click", HTTP_POST, handlePsTrigger);
  gServer->on("/api/ps/status", HTTP_GET, handlePsStatus);
  gServer->on("/api/ps/config", HTTP_POST, handlePsConfig);
  gServer->on("/api/wol", HTTP_POST, handleWolConfig);
  gServer->on("/api/ota", HTTP_POST, handleOtaConfig);
  gServer->onNotFound(handleNotFound);
}

}  // namespace WebApi
