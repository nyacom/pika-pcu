#pragma once

#include <Arduino.h>
#include <ESP8266WebServer.h>

#include "config_store.h"

namespace WebApi {

using LogFn = void (*)(const String&);

struct Context {
  ESP8266WebServer* server;
  PersistentConfig* config;
  bool* apMode;
  LogFn logger;
};

void begin(const Context& context);

}  // namespace WebApi
