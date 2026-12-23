#pragma once
#include <time.h>

// PCF85063 hardware clock (I2C). Stores time in UTC.

bool rtcRead(time_t &utc);         // false — RTC not responding or time was lost
bool rtcWrite(time_t utc);
