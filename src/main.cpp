#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <WebSocketsServer.h>
#include <ArduinoOTA.h>

#include "config_store.h"
#include "ps_control.h"
#include "web_api.h"
#include "wol_service.h"

// Default Wi-Fi credentials (used when no saved config exists).
const char* WIFI_SSID = "your_wifi_ssid";
const char* WIFI_PASSWORD = "your_wifi_password";

// Fallback AP credentials (min 8 chars for password).
const char* AP_SSID = "ESP_SETUP";
const char* AP_PASSWORD = "esp01pass";

// OTA settings.
const char* OTA_HOSTNAME = "esp01-psc";
const char* OTA_PASSWORD = "otapass01";

// ESP-01 usable GPIO is limited. Adjust pin/level to your hardware design.
const uint8_t PS_CTRL_PIN = 0;
const uint8_t PS_ACTIVE_LEVEL = LOW;
const uint8_t PS_STATE_PIN = 3;
const uint8_t PS_STATE_ON_LEVEL = LOW;
const uint16_t WOL_PORT = 9;

ESP8266WebServer server(80);
WebSocketsServer webSocket(81);

bool apMode = false;
PersistentConfig config;
bool otaRuntimeEnabled = false;

void logLine(const String& message) {
  webSocket.broadcastTXT(message.c_str());
}

bool connectSta(const String& ssid, const String& password) {
  apMode = false;
  WiFi.mode(WIFI_STA);
  WiFi.setSleepMode(WIFI_MODEM_SLEEP);
  WiFi.setOutputPower(static_cast<float>(config.wifiTxPower));
  WiFi.begin(ssid.c_str(), password.c_str());
  logLine("Connecting to Wi-Fi...");

  uint8_t retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 60) {
    delay(500);
    retry++;
  }

  return WiFi.status() == WL_CONNECTED;
}

void startApFallback() {
  logLine("Wi-Fi connection failed. Starting AP mode...");
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);

  if (!WiFi.softAP(AP_SSID, AP_PASSWORD)) {
    logLine("SoftAP start failed.");
    return;
  }

  apMode = true;
  logLine("AP started. SSID: " + String(AP_SSID));
  logLine("AP IP: " + WiFi.softAPIP().toString());
}

void onWebSocketEvent(uint8_t clientNum, WStype_t type, uint8_t* payload, size_t length) {
  (void)payload;
  (void)length;

  if (type == WStype_CONNECTED) {
    IPAddress ip = webSocket.remoteIP(clientNum);
    String message = "WS client connected #" + String(clientNum) + " from " + ip.toString();
    logLine(message);
    webSocket.sendTXT(clientNum, "Connected to ESP-01 debug stream");
  } else if (type == WStype_DISCONNECTED) {
    logLine("WS client disconnected #" + String(clientNum));
  }
}

void setupOta() {
  ArduinoOTA.setHostname(config.deviceHostname.c_str());
  ArduinoOTA.setPassword(OTA_PASSWORD);

  ArduinoOTA.onStart([]() {
    logLine("OTA update start");
  });

  ArduinoOTA.onEnd([]() {
    logLine("OTA update end");
  });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    (void)progress;
    (void)total;
  });

  ArduinoOTA.onError([](ota_error_t error) {
    String message = "OTA Error[" + String(error) + "]: ";
    if (error == OTA_AUTH_ERROR) {
      message += "Auth Failed";
    } else if (error == OTA_BEGIN_ERROR) {
      message += "Begin Failed";
    } else if (error == OTA_CONNECT_ERROR) {
      message += "Connect Failed";
    } else if (error == OTA_RECEIVE_ERROR) {
      message += "Receive Failed";
    } else if (error == OTA_END_ERROR) {
      message += "End Failed";
    }
    logLine(message);
  });

  ArduinoOTA.begin();
  logLine("Arduino OTA ready: " + config.deviceHostname);
}

void startMdns() {
  if (apMode) {
    logLine("mDNS skipped in AP mode");
    return;
  }

  if (MDNS.begin(config.deviceHostname.c_str())) {
    logLine("mDNS started: http://" + config.deviceHostname + ".local/");
  } else {
    logLine("mDNS start failed");
  }
}

void setup() {
  delay(50);

  String defaultWolMac = WiFi.macAddress();
  ConfigStore::load(config, WIFI_SSID, WIFI_PASSWORD, OTA_HOSTNAME, defaultWolMac);
  otaRuntimeEnabled = config.otaEnabled;

  PsControl::begin(PS_CTRL_PIN, PS_ACTIVE_LEVEL, PS_STATE_PIN, PS_STATE_ON_LEVEL, logLine);

  bool connected = connectSta(config.wifiSsid, config.wifiPassword);
  if (!connected) {
    startApFallback();
  } else {
    logLine("Connected. IP: " + WiFi.localIP().toString());
  }

  webSocket.begin();
  webSocket.onEvent(onWebSocketEvent);
  logLine("WebSocket server started on ws://<ip>:81");

  if (!WolService::begin(WOL_PORT, config.wolTargetMac, config.psShortMs, logLine, PsControl::startPulse)) {
    if (ConfigStore::normalizeMacAddress(defaultWolMac, config.wolTargetMac) &&
        WolService::begin(WOL_PORT, config.wolTargetMac, config.psShortMs, logLine, PsControl::startPulse)) {
      ConfigStore::saveWolMac(config, config.wolTargetMac);
    }
  }

  WebApi::begin({&server, &config, &apMode, logLine});
  server.begin();

  startMdns();
  if (otaRuntimeEnabled) {
    setupOta();
  } else {
    logLine("OTA disabled by config");
  }
  logLine("HTTP server started.");
}

void loop() {
  server.handleClient();
  webSocket.loop();
  WolService::loop();
  PsControl::loop();
  MDNS.update();
  if (otaRuntimeEnabled) {
    ArduinoOTA.handle();
  }
}
