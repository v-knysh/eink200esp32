/*
  E-paper clock for Waveshare ESP32-S3-ePaper-1.54 V2

  File structure:
    epaperdisplay.ino   — main logic: when to sync, when to draw, when to sleep
    config.h            — pins, time zone, settings
    secrets.h           — Wi-Fi credentials
    power.h/.cpp        — power, battery, deep sleep
    rtc_clock.h/.cpp    — PCF85063 hardware clock
    sensor_shtc3.h/.cpp — temperature/humidity
    time_sync.h/.cpp    — Wi-Fi + NTP
    clock_ui.h/.cpp     — drawing on the screen

  Libraries: GxEPD2, U8g2_for_Adafruit_GFX (+ Adafruit GFX, Adafruit BusIO)

  BOOT button: wake up, sync time from the internet and fully redraw the screen.
*/

#include <Wire.h>
#include <esp_sleep.h>
#include <sys/time.h>

#include "config.h"
#include "power.h"
#include "rtc_clock.h"
#include "sensor_shtc3.h"
#include "time_sync.h"
#include "clock_ui.h"

// Variables in RTC memory — survive deep sleep (but not a reset/power loss)
RTC_DATA_ATTR uint32_t partialsSinceFull = 0;
RTC_DATA_ATTR int      lastSyncYday      = -1;
RTC_DATA_ATTR time_t   lastSyncTime      = 0;
RTC_DATA_ATTR uint16_t wakesUntilRetry   = 0;
RTC_DATA_ATTR int32_t  lastDrawnMinute   = -1;

// One cycle: read the time, sync if needed, draw a frame
static void runCycle(bool coldStart, bool forceSync, bool forceFull) {
  time_t now = 0;
  bool valid = rtcRead(now);
  if (valid) {
    timeval tv = {now, 0};
    settimeofday(&tv, nullptr);   // system time = RTC time
  }
  struct tm local = {};
  if (valid) localtime_r(&now, &local);

  // --- Sync ---
  bool dailySync = valid && local.tm_hour == SYNC_HOUR && local.tm_yday != lastSyncYday;
  bool retrySync = !valid && wakesUntilRetry == 0;
  if (forceSync || dailySync || retrySync) {
    if (syncTimeFromNtp()) {
      time(&now);
      valid = true;
      lastSyncTime = now;
      wakesUntilRetry = 0;
    } else if (!valid) {
      wakesUntilRetry = SYNC_RETRY_WAKES;
    }
    if (valid) {
      localtime_r(&now, &local);
      lastSyncYday = local.tm_yday;
    }
  } else if (wakesUntilRetry > 0) {
    wakesUntilRetry--;
  }

  // --- Need to draw? (sleep timer is imprecise, we may have woken up early) ---
  int32_t minuteKey = valid ? (local.tm_yday * 1440 + local.tm_hour * 60 + local.tm_min) : -2;
  if (!coldStart && !forceFull && minuteKey == lastDrawnMinute) {
    Serial.println("Minute unchanged — skipping redraw");
    return;
  }

  ClockView v = {};
  v.timeValid  = valid;
  v.local      = local;
  v.batteryV   = batteryVoltage();
  v.batteryPct = batteryPercent(v.batteryV);
  v.hasClimate = shtc3Read(v.tempC, v.humidity);
  v.lastSync   = lastSyncTime;

  bool full = coldStart || forceFull || partialsSinceFull >= FULL_REFRESH_EVERY;
  Serial.printf("Drawing %02d:%02d (%s), battery %.2f V\n",
                local.tm_hour, local.tm_min, full ? "full" : "partial", v.batteryV);
  uiDraw(v, full);
  partialsSinceFull = full ? 0 : partialsSinceFull + 1;
  lastDrawnMinute = minuteKey;
}

// How long to sleep until the start of the next minute (+0.3 s margin)
static uint64_t microsToNextMinute() {
  timeval tv;
  gettimeofday(&tv, nullptr);
  if (tv.tv_sec < 1700000000) return 60ULL * 1000000ULL;   // no valid time — just one minute
  uint64_t intoMinute = (tv.tv_sec % 60) * 1000000ULL + tv.tv_usec;
  return 60ULL * 1000000ULL - intoMinute + 300000ULL;
}

void setup() {
  powerInit();
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);
  setenv("TZ", TZ_INFO, 1);
  tzset();

  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  bool button = cause == ESP_SLEEP_WAKEUP_EXT0;
  bool cold   = cause != ESP_SLEEP_WAKEUP_TIMER && !button;   // power-on or reset
  if (cold) {
    delay(1500);   // time to open the Serial Monitor
    Serial.println("\n=== E-paper clock: cold start ===");
  }

  uiBegin(cold);
  runCycle(cold, cold || button, button);

#if USE_DEEP_SLEEP
  uiSleep();
  powerDeepSleep(microsToNextMinute());
#endif
}

void loop() {
  // Only reached with USE_DEEP_SLEEP 0
  static bool lastBtn = HIGH;
  bool btn = digitalRead(BTN_BOOT);
  if (lastBtn == HIGH && btn == LOW) {
    runCycle(false, true, true);
  }
  lastBtn = btn;

  static uint32_t lastCheck = 0;
  if (millis() - lastCheck > 1000) {
    lastCheck = millis();
    runCycle(false, false, false);   // decides by itself whether the minute changed
  }
  delay(20);
}
