#include "web_api.h"

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <Updater.h>

#include "ps_control.h"
#include "web_assets.h"
#include "wol_service.h"

namespace WebApi {
namespace {

ESP8266WebServer* gServer = nullptr;
PersistentConfig* gConfig = nullptr;
bool* gApMode = nullptr;
LogFn gLog = nullptr;
bool gFwUploadOk = false;
bool gFwUploadHasError = false;

String fwUpdateErrorText(uint8_t error) {
  switch (error) {
    case UPDATE_ERROR_OK:
      return "No error";
    case UPDATE_ERROR_WRITE:
      return "Flash write failed";
    case UPDATE_ERROR_ERASE:
      return "Flash erase failed";
    case UPDATE_ERROR_READ:
      return "Flash read failed";
    case UPDATE_ERROR_SPACE:
      return "Not enough space";
    case UPDATE_ERROR_SIZE:
      return "Firmware size invalid";
    case UPDATE_ERROR_STREAM:
      return "Upload stream error";
    case UPDATE_ERROR_MD5:
      return "MD5 mismatch";
    case UPDATE_ERROR_MAGIC_BYTE:
      return "Firmware header invalid";
    case UPDATE_ERROR_FLASH_CONFIG:
      return "Flash config mismatch";
    case UPDATE_ERROR_NEW_FLASH_CONFIG:
      return "New flash config invalid";
    case UPDATE_ERROR_BOOTSTRAP:
      return "Bootstrapping failed";
    case UPDATE_ERROR_SIGN:
      return "Signature verification failed";
    case UPDATE_ERROR_NO_DATA:
      return "No update data";
    case UPDATE_ERROR_OOM:
      return "Out of memory";
    default:
      return "Unknown error";
  }
}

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
  html.replace("{{PS_MODE}}", PsControl::modeKey());
  html.replace("{{PS_MODE_TEXT}}", PsControl::modeText());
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

  if (PsControl::mode() == PS_MODE_ATX_PS_ON) {
    gServer->send(200, "application/json", "{\"ok\":true,\"message\":\"PS latch updated\"}");
  } else {
    gServer->send(200, "application/json", "{\"ok\":true,\"message\":\"PS pulse started\"}");
  }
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

  PsControl::setAtxLongPressMs(gConfig->psLongMs);
  WolService::setShortPulseMs(gConfig->psShortMs);
  logLine("PS config updated: short=" + String(gConfig->psShortMs) + "ms long=" + String(gConfig->psLongMs) + "ms");
  gServer->send(200, "application/json", "{\"ok\":true,\"message\":\"PS config saved\"}");
}

void handlePsMode() {
  String modeArg = gServer->arg("mode");
  modeArg.trim();
  modeArg.toLowerCase();

  uint8_t mode;
  if (modeArg == "momentary" || modeArg == "0") {
    mode = PS_MODE_MOMENTARY;
  } else if (modeArg == "atx_ps_on" || modeArg == "atx" || modeArg == "1") {
    mode = PS_MODE_ATX_PS_ON;
  } else {
    gServer->send(400, "application/json", "{\"ok\":false,\"message\":\"mode must be momentary or atx_ps_on\"}");
    return;
  }

  if (!ConfigStore::savePsControlMode(*gConfig, mode)) {
    gServer->send(500, "application/json", "{\"ok\":false,\"message\":\"Failed to save PS mode\"}");
    return;
  }

  PsControl::setMode(mode);

  String body = "{\"ok\":true,\"message\":\"PS mode saved\",\"mode\":\"";
  body += PsControl::modeKey();
  body += "\",\"mode_text\":\"";
  body += PsControl::modeText();
  body += "\"}";

  gServer->send(200, "application/json", body);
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

void handleFirmwareUpload() {
  if (!gFwUploadOk || gFwUploadHasError) {
    String body = "{\"ok\":false,\"message\":\"Upload failed: ";
    body += fwUpdateErrorText(Update.getError());
    body += "\"}";
    gServer->send(500, "application/json", body);
    return;
  }

  gServer->send(200, "application/json", "{\"ok\":true,\"message\":\"Firmware uploaded. Rebooting...\"}");
  logLine("Firmware upload completed. Rebooting...");
  delay(300);
  ESP.restart();
}

void onFirmwareUpload() {
  HTTPUpload& upload = gServer->upload();

  if (upload.status == UPLOAD_FILE_START) {
    gFwUploadOk = false;
    gFwUploadHasError = false;
    uint32_t maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
    if (!Update.begin(maxSketchSpace)) {
      gFwUploadHasError = true;
      logLine("Firmware upload begin failed: " + fwUpdateErrorText(Update.getError()));
      return;
    }
    logLine("Firmware upload started: " + upload.filename);
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (gFwUploadHasError) {
      return;
    }

    size_t written = Update.write(upload.buf, upload.currentSize);
    if (written != upload.currentSize) {
      gFwUploadHasError = true;
      logLine("Firmware upload write failed: " + fwUpdateErrorText(Update.getError()));
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (gFwUploadHasError) {
      return;
    }

    if (Update.end(true)) {
      gFwUploadOk = true;
      logLine("Firmware upload final size: " + String(upload.totalSize) + " bytes");
    } else {
      gFwUploadHasError = true;
      logLine("Firmware upload finalize failed: " + fwUpdateErrorText(Update.getError()));
    }
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    gFwUploadHasError = true;
    logLine("Firmware upload aborted");
  }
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
  gServer->on("/api/ps/mode", HTTP_POST, handlePsMode);
  gServer->on("/api/wol", HTTP_POST, handleWolConfig);
  gServer->on("/api/ota", HTTP_POST, handleOtaConfig);
  gServer->on("/api/fw/upload", HTTP_POST, handleFirmwareUpload, onFirmwareUpload);
  gServer->onNotFound(handleNotFound);
}

}  // namespace WebApi
