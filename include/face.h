#pragma once
#include <Arduino.h>
// Alles wat je ziet: cijfers, nachtstand, slotmachine, dubbele punt en LED's
namespace face {
void begin();
void update();                 // elke loop aanroepen
void setNight(bool on);
bool isNight();
void startAcp();               // slotmachine
uint8_t shown(uint8_t tube);   // cijfer op buis 0..3, >9 = leeg
}
