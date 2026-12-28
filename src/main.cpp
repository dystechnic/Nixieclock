#include <Arduino.h>
#include "face.h"
#include "mqtt.h"
#include "net_setup.h"
#include "state.h"
#include "timesync.h"
#include "webui.h"

Config cfg;

void setup() {
  face::begin();          // eerst: buizen uit tijdens het opstarten
  Serial.begin(115200);
  cfg.load();
  netsetup::begin();
  timesync::begin();
  mqttha::begin();
  webui::begin();
}

void loop() {
  webui::loop();
  netsetup::loop();
  mqttha::loop();
  face::update();
  timesync::loop();
  delay(2);
}
