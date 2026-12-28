#include "net_setup.h"
#include <WiFi.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include "display.h"
#include "state.h"

namespace {
const uint8_t BOOT_BUTTON = 0;
uint32_t rebootAt = 0;

void startAp() { WiFi.mode(WIFI_AP_STA); WiFi.softAP("NixieKlok", "nixie1234"); }

// Geen wifi na 30 s, of BOOT 3 s ingedrukt: eigen toegangspunt openen
void checkFallback() {
  static uint32_t pressed = 0;
  static bool apTried = false;
  if (digitalRead(BOOT_BUTTON)) pressed = 0;
  else if (!pressed) pressed = millis();
  bool noWifi = !apTried && millis() > 30000 && cfg.ssid.length() && WiFi.status() != WL_CONNECTED;
  if (noWifi || (pressed && millis() - pressed > 3000)) { apTried = true; pressed = 0; startAp(); }
}
}

namespace netsetup {
void requestReboot() { rebootAt = millis() + 1000; }

void begin() {
  pinMode(BOOT_BUTTON, INPUT_PULLUP);
  WiFi.setHostname(cfg.host.c_str());
  if (cfg.ssid.length()) { WiFi.mode(WIFI_STA); WiFi.begin(cfg.ssid.c_str(), cfg.wpass.c_str()); }
  else startAp();
  MDNS.begin(cfg.host.c_str());
  MDNS.addService("http", "tcp", 80);
  ArduinoOTA.setHostname(cfg.host.c_str());
  ArduinoOTA.setPassword(cfg.admin.c_str());
  ArduinoOTA.onStart([] { disp::brightness(0); });
  ArduinoOTA.begin();
}

void loop() {
  ArduinoOTA.handle();
  checkFallback();
  if (rebootAt && millis() > rebootAt) ESP.restart();
}
}
