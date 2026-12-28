#pragma once
// Wifi, toegangspunt, mDNS, OTA en herstarten
namespace netsetup {
void begin();
void loop();
void requestReboot();   // herstart over 1 seconde
}
