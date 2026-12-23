#pragma once
#include <time.h>

// Everything needed to draw one clock frame
struct ClockView {
  bool      timeValid;
  struct tm local;       // local time
  float     batteryV;
  int       batteryPct;
  bool      hasClimate;
  float     tempC;
  float     humidity;
  time_t    lastSync;    // 0 = never synced
};

void uiBegin(bool coldStart);                      // coldStart=true -> first refresh is full
void uiDraw(const ClockView &v, bool fullRefresh); // false = fast partial refresh
void uiSleep();                                    // put the panel to sleep (RAM is retained)
