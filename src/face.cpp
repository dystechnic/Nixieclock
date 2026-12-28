#include "face.h"
#include "display.h"
#include "mqtt_ha.h"
#include "state.h"
#include "time_sync.h"

namespace {
bool night = false, deepRun = false;
uint32_t acpStart = 0;
uint8_t digits_[4] = {disp::BLANK, disp::BLANK, disp::BLANK, disp::BLANK};

int minutesOf(const String& s) { return s.substring(0, 2).toInt() * 60 + s.substring(3).toInt(); }

bool inNightWindow(const tm& t) {
  int now = t.tm_hour * 60 + t.tm_min, a = minutesOf(cfg.nstart), b = minutesOf(cfg.nend);
  return a <= b ? (now >= a && now < b) : (now >= a || now < b);
}

// Nachtschema en geplande slotmachine, één keer per seconde
void schedule(time_t now, const tm& t) {
  static time_t lastSec = 0;
  static int lastWindow = -1;
  if (now == lastSec) return;
  lastSec = now;
  int w = cfg.sched ? inNightWindow(t) : -1;
  if (w != lastWindow && w >= 0) face::setNight(w);   // alleen op de overgang: handbediening blijft geldig
  lastWindow = w;
  if (!night && cfg.acpEvery && t.tm_sec == 30 && (t.tm_hour * 60 + t.tm_min) % cfg.acpEvery == 0) face::startAcp();
}

void composeTime(time_t now, const tm& t, uint8_t d[4]) {
  bool date = cfg.dateEvery >= 10 && now % cfg.dateEvery < 3;
  int h = cfg.h24 ? t.tm_hour : (t.tm_hour % 12 ? t.tm_hour % 12 : 12);
  int a = date ? t.tm_mday : h, b = date ? t.tm_mon + 1 : t.tm_min;
  d[0] = a / 10; d[1] = a % 10; d[2] = b / 10; d[3] = b % 10;
  if (cfg.lzb >= 1 && d[0] == 0) d[0] = disp::BLANK;
  if (cfg.lzb == 2 && !date && h == 0) d[1] = disp::BLANK;
}

void applyEffects(uint32_t ms, uint8_t d[4]) {
  if (deepRun) {                                     // alle kathodes rustig doorlopen
    for (int i = 0; i < 4; i++) d[i] = (ms / 500 + i * 2) % 10;
  } else if (acpStart) {                             // slotmachine: van links naar rechts stoppen
    uint32_t el = ms - acpStart, total = cfg.acpSec * 1000UL;
    if (el >= total) acpStart = 0;
    else for (int i = 0; i < 4; i++)
      if (el < total * (i + 2) / 5) d[i] = (el / 60 + i * 3) % 10;
  }
}

void updateLeds(uint32_t ms) {
  bool on = cfg.ledOn && !(night && cfg.nleds);
  for (int i = 0; i < 4; i++) {
    float fx = 1;
    if (cfg.ledfx == 1) fx = 0.55f - 0.45f * cosf(ms / 800.0f);
    if (cfg.ledfx == 2) fx = 0.55f - 0.45f * cosf(ms / 400.0f - i * 1.2f);
    ledcWrite(i, on ? int(cfg.led[i] * cfg.ledAll / 255 * fx) : 0);
  }
}
}

namespace face {
void begin() { disp::begin(); }
bool isNight() { return night; }
void startAcp() { acpStart = millis() | 1; }
uint8_t shown(uint8_t tube) { return digits_[tube]; }

void setNight(bool on) {
  if (on == night) return;
  night = on;
  mqttha::markDirty();
}

void update() {
  uint32_t ms = millis();
  time_t now = time(nullptr); tm t; localtime_r(&now, &t);
  bool valid = timesync::valid();

  if (valid) schedule(now, t);
  deepRun = valid && cfg.deep == t.tm_hour && t.tm_min < 10;

  uint8_t d[4] = {disp::BLANK, disp::BLANK, disp::BLANK, disp::BLANK};
  if (valid) composeTime(now, t, d);
  applyEffects(ms, d);
  memcpy(digits_, d, 4);

  bool dark = night && !deepRun;
  uint8_t out[4];
  for (int i = 0; i < 4; i++) out[i] = (dark || d[i] > 9) ? disp::BLANK : cfg.map[d[i]] - '0';
  disp::digits(out);
  disp::brightness(dark ? 0 : cfg.bright);
  digitalWrite(disp::COLON, !dark && (cfg.colon == 1 || (cfg.colon == 2 && ms % 1000 < 500)));
  updateLeds(ms);
}
}
