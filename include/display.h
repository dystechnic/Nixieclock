#pragma once
#include <Arduino.h>
#include <SPI.h>

namespace disp {
const uint8_t SER = 23, SCK_ = 18, RCK = 17, OE = 16, COLON = 32;
const uint8_t LED[4] = {25, 26, 27, 33};
const uint8_t BLANK = 15;                 // K155ID1: code 10..15 = alles uit

inline void begin() {
  pinMode(OE, OUTPUT); digitalWrite(OE, HIGH);   // buizen uit tijdens opstarten
  pinMode(RCK, OUTPUT); pinMode(COLON, OUTPUT);
  SPI.begin(SCK_, -1, SER, -1);
  for (int i = 0; i < 4; i++) { ledcSetup(i, 5000, 8); ledcAttachPin(LED[i], i); }
  ledcSetup(4, 500, 8); ledcAttachPin(OE, 4); ledcWrite(4, 256);
}
// d[0] = linker buis
inline void digits(const uint8_t d[4]) {
  static uint32_t last = 0xFFFFFFFF;
  uint16_t w = d[0] | d[1] << 4 | d[2] << 8 | d[3] << 12;
  if (w == last) return;
  last = w;
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  SPI.transfer16(w);
  SPI.endTransaction();
  digitalWrite(RCK, HIGH); digitalWrite(RCK, LOW);
}
inline void brightness(int pct) {          // OE is actief laag
  ledcWrite(4, pct <= 0 ? 256 : (100 - pct) * 256 / 100);
}
}
