#include "web_ui.h"
#include <WebServer.h>
#include <ArduinoJson.h>
#include "face.h"
#include "mqtt_ha.h"
#include "net_setup.h"
#include "state.h"
#include "time_sync.h"
#include "webpage.h"

namespace {
WebServer web(80);

bool auth() {
  if (web.authenticate("admin", cfg.admin.c_str())) return true;
  web.requestAuthentication();
  return false;
}

// De eigen header blokkeert verzoeken die van andere sites komen
bool body(JsonDocument& d) {
  if (!auth()) return false;
  if (web.header("X-Nixie") != "1" || deserializeJson(d, web.arg("plain"))) { web.send(400); return false; }
  return true;
}

void handleRoot() {
  if (auth()) web.send_P(200, "text/html", PAGE);
}

void handleState() {
  if (!auth()) return;
  JsonDocument d;
  cfg.toJson(d["cfg"].to<JsonObject>(), false);
  d["night"] = face::isNight();
  d["synced"] = timesync::synced() || timesync::valid();
  for (int i = 0; i < 4; i++) d["shown"][i] = face::shown(i) > 9 ? String(" ") : String(face::shown(i));
  String s; serializeJson(d, s);
  web.send(200, "application/json", s);
}

void handleCommand() {
  JsonDocument d;
  if (!body(d)) return;
  String c = d["cmd"] | "";
  if (c == "night") face::setNight(true);
  else if (c == "day") face::setNight(false);
  else if (c == "acp") face::startAcp();
  else if (c == "time" && !timesync::setLocal(d["time"] | "")) { web.send(400); return; }
  web.send(200, "application/json", "{}");
}

// Instellingen die pas na een herstart werken
bool needsReboot(const Config& old) {
  return old.ssid != cfg.ssid || old.wpass != cfg.wpass || old.host != cfg.host || old.mqtt != cfg.mqtt ||
         old.mport != cfg.mport || old.muser != cfg.muser || old.mpass != cfg.mpass || old.admin != cfg.admin ||
         old.tz != cfg.tz || old.ntp != cfg.ntp;
}

void handleConfig() {
  JsonDocument d;
  if (!body(d)) return;
  if (d["admin"].is<const char*>() && strlen(d["admin"]) < 8) { web.send(400); return; }
  Config old = cfg;
  cfg.fromJson(d.as<JsonObjectConst>());
  cfg.save();
  mqttha::markDirty();
  bool reboot = needsReboot(old);
  web.send(200, "application/json", reboot ? "{\"reboot\":true}" : "{}");
  if (reboot) netsetup::requestReboot();
}
}

namespace webui {
void begin() {
  web.on("/", handleRoot);
  web.on("/api/state", handleState);
  web.on("/api/cmd", HTTP_POST, handleCommand);
  web.on("/api/config", HTTP_POST, handleConfig);
  const char* headers[] = {"X-Nixie"};
  web.collectHeaders(headers, 1);
  web.begin();
}
void loop() { web.handleClient(); }
}
