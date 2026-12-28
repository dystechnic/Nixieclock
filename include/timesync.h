#pragma once
#include <Arduino.h>
namespace timesync {
void begin();                        // RTC uitlezen, tijdzone en NTP instellen
void loop();                         // RTC bijwerken na NTP
bool valid();                        // is er een bruikbare tijd?
bool synced();                       // is NTP gelukt sinds het opstarten?
bool setLocal(const char* isoTime);  // "2026-12-31T23:59" (lokale tijd)
}
