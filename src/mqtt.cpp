#include "mqtt_ha.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "face.h"
#include "state.h"

namespace {
WiFiClient net;
PubSubClient mqtt(net);
bool dirty = true;

String topic(const char* s) { return cfg.host + "/" + s; }

void discover(const char* comp, const char* id, const char* name, bool hasState) {
  JsonDocument d;
  String uid = cfg.host + "_" + id;
  if (hasState) d["state_topic"] = topic(id);
  d["command_topic"] = topic(id) + "/set";
  if (!strcmp(id, "led")) {
    d["brightness_state_topic"] = topic("led_bri");
    d["brightness_command_topic"] = topic("led_bri/set");
  }
  if (!strcmp(id, "bright")) { d["min"] = 10; d["max"] = 100; d["unit_of_measurement"] = "%"; }
  d["name"] = name; d["unique_id"] = uid; d["availability_topic"] = topic("status");
  d["device"]["identifiers"][0] = cfg.host;
  d["device"]["name"] = "Nixieklok";
  d["device"]["model"] = "IN-14 4-digit";
  String s; serializeJson(d, s);
  mqtt.publish(("homeassistant/" + String(comp) + "/" + uid + "/config").c_str(), s.c_str(), true);
}

void announce() {
  discover("switch", "night", "Nachtstand", true);
  discover("switch", "sched", "Nachtschema", true);
  discover("light", "led", "Buisverlichting", true);
  discover("number", "bright", "Helderheid buizen", true);
  discover("button", "acp", "Slotmachine", false);
}

void publishState() {
  mqtt.publish(topic("night").c_str(), face::isNight() ? "ON" : "OFF", true);
  mqtt.publish(topic("sched").c_str(), cfg.sched ? "ON" : "OFF", true);
  mqtt.publish(topic("led").c_str(), cfg.ledOn ? "ON" : "OFF", true);
  mqtt.publish(topic("led_bri").c_str(), String(cfg.ledAll).c_str(), true);
  mqtt.publish(topic("bright").c_str(), String(cfg.bright).c_str(), true);
}

void onMessage(char* tp, byte* pl, unsigned int len) {
  String t = tp, v;
  for (unsigned i = 0; i < len; i++) v += (char)pl[i];
  if (t == topic("night/set")) face::setNight(v == "ON");
  else if (t == topic("acp/set")) face::startAcp();
  else {
    if (t == topic("sched/set")) cfg.sched = v == "ON";
    else if (t == topic("led/set")) cfg.ledOn = v == "ON";
    else if (t == topic("led_bri/set")) cfg.ledAll = constrain(v.toInt(), 0, 255);
    else if (t == topic("bright/set")) cfg.bright = constrain(v.toInt(), 10, 100);
    else return;
    cfg.save(); dirty = true;
  }
}

// connect() kan kort blokkeren als de broker weg is, daarom maar elke 30 s
bool reconnect() {
  static uint32_t last = 0;
  if (millis() - last < 30000 && last) return false;
  last = millis();
  const char* user = cfg.muser.length() ? cfg.muser.c_str() : nullptr;
  const char* pass = cfg.muser.length() ? cfg.mpass.c_str() : nullptr;
  if (!mqtt.connect(cfg.host.c_str(), user, pass, topic("status").c_str(), 0, true, "offline")) return false;
  mqtt.publish(topic("status").c_str(), "online", true);
  mqtt.subscribe(topic("+/set").c_str());
  announce();
  dirty = true;
  return true;
}
}

namespace mqttha {
void markDirty() { dirty = true; }

void begin() {
  mqtt.setServer(cfg.mqtt.c_str(), cfg.mport);
  mqtt.setCallback(onMessage);
  mqtt.setBufferSize(1024);
  mqtt.setSocketTimeout(2);
  net.setTimeout(2);
}

void loop() {
  if (!cfg.mqtt.length() || WiFi.status() != WL_CONNECTED) return;
  if (!mqtt.connected() && !reconnect()) return;
  mqtt.loop();
  if (dirty) { publishState(); dirty = false; }
}
}
