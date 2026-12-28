#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <Preferences.h>

struct Config {
  bool h24 = true, sched = true, nleds = true, ledOn = true;
  int lzb = 1, bright = 100, colon = 2, dateEvery = 0;
  int ledAll = 120, led[4] = {255, 255, 255, 255}, ledfx = 0;
  int acpEvery = 10, acpSec = 6, deep = 3, mport = 1883;
  String nstart = "23:00", nend = "07:00", map = "0123456789";
  String ssid, wpass, host = "nixie", tz = "CET-1CEST,M3.5.0,M10.5.0/3", ntp = "nl.pool.ntp.org";
  String admin = "nixie1234", mqtt, muser, mpass;

  template <class F> void fields(F f) {
    f("h24", h24); f("sched", sched); f("nleds", nleds); f("ledOn", ledOn);
    f("lzb", lzb); f("bright", bright); f("colon", colon); f("dateEvery", dateEvery);
    f("ledAll", ledAll); f("led0", led[0]); f("led1", led[1]); f("led2", led[2]); f("led3", led[3]); f("ledfx", ledfx);
    f("acpEvery", acpEvery); f("acpSec", acpSec); f("deep", deep); f("mport", mport);
    f("nstart", nstart); f("nend", nend); f("map", map); f("ssid", ssid); f("wpass", wpass);
    f("host", host); f("tz", tz); f("ntp", ntp); f("admin", admin); f("mqtt", mqtt); f("muser", muser); f("mpass", mpass);
  }
  void toJson(JsonObject o, bool secrets) {
    fields([&](const char* k, auto& v) {
      if (secrets || (strcmp(k, "wpass") && strcmp(k, "mpass") && strcmp(k, "admin"))) o[k] = v;
    });
  }
  void fromJson(JsonObjectConst o) {
    fields([&](const char* k, auto& v) {
      using T = std::decay_t<decltype(v)>;
      if (o[k].template is<T>()) v = o[k].template as<T>();
    });
    bright = constrain(bright, 10, 100); ledAll = constrain(ledAll, 0, 255);
    for (int& l : led) l = constrain(l, 0, 255);
    acpSec = constrain(acpSec, 2, 60); acpEvery = constrain(acpEvery, 0, 1440);
    if (map.length() != 10) map = "0123456789";
  }
  void load() {
    Preferences p; p.begin("nixie", true);
    JsonDocument d;
    if (!deserializeJson(d, p.getString("cfg", "{}"))) fromJson(d.as<JsonObjectConst>());
    p.end();
  }
  void save() {
    JsonDocument d; toJson(d.to<JsonObject>(), true);
    String s; serializeJson(d, s);
    Preferences p; p.begin("nixie", false); p.putString("cfg", s); p.end();
  }
};
