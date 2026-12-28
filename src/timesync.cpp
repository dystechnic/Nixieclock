#include "time_sync.h"
#include <RTClib.h>
#include <esp_sntp.h>
#include <sys/time.h>
#include "state.h"

namespace {
RTC_DS3231 rtc;
bool hasRtc = false;
volatile bool ntpSynced = false;

void onNtp(timeval*) { ntpSynced = true; }
void setSystem(time_t t) { timeval tv = {t, 0}; settimeofday(&tv, nullptr); }
}

namespace timesync {
bool valid() { return time(nullptr) > 1700000000; }
bool synced() { return ntpSynced; }

void begin() {
  Wire.begin(21, 22);
  hasRtc = rtc.begin();
  if (hasRtc && !rtc.lostPower()) setSystem((time_t)rtc.now().unixtime());
  setenv("TZ", cfg.tz.c_str(), 1); tzset();
  sntp_set_time_sync_notification_cb(onNtp);
  configTzTime(cfg.tz.c_str(), cfg.ntp.c_str());
}

void loop() {
  static uint32_t last = 0;
  if (!ntpSynced || !hasRtc) return;
  if (!last || millis() - last > 3600000UL) {
    last = millis() | 1;
    rtc.adjust(DateTime((uint32_t)time(nullptr)));
  }
}

bool setLocal(const char* isoTime) {
  tm t = {}; int y, mo, day, h, mi;
  if (sscanf(isoTime, "%d-%d-%dT%d:%d", &y, &mo, &day, &h, &mi) != 5) return false;
  t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = day; t.tm_hour = h; t.tm_min = mi; t.tm_isdst = -1;
  time_t epoch = mktime(&t);
  setSystem(epoch);
  if (hasRtc) rtc.adjust(DateTime((uint32_t)epoch));
  return true;
}
}
