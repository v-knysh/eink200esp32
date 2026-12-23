#include "rtc_clock.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>

// PCF85063 registers: 0x04 seconds .. 0x0A year, all in BCD
static const uint8_t REG_SECONDS = 0x04;

static uint8_t bcd2dec(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
static uint8_t dec2bcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

// Days since 1970-01-01 (Howard Hinnant's algorithm)
static int64_t daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const int yoe = y - era * 400;
  const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (int64_t)era * 146097 + doe - 719468;
}

bool rtcRead(time_t &utc) {
  Wire.beginTransmission(PCF85063_ADDR);
  Wire.write(REG_SECONDS);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(PCF85063_ADDR, 7) != 7) return false;

  uint8_t rawSec = Wire.read();
  uint8_t mi = bcd2dec(Wire.read() & 0x7F);
  uint8_t h  = bcd2dec(Wire.read() & 0x3F);
  uint8_t d  = bcd2dec(Wire.read() & 0x3F);
  Wire.read();                                   // weekday — not needed
  uint8_t mo = bcd2dec(Wire.read() & 0x1F);
  int     y  = 2000 + bcd2dec(Wire.read());

  if (rawSec & 0x80) return false;               // OS bit: oscillator stopped, time is unreliable
  if (y < 2024 || mo < 1 || mo > 12 || d < 1)  return false;

  uint8_t s = bcd2dec(rawSec & 0x7F);
  utc = (time_t)(daysFromCivil(y, mo, d) * 86400 + h * 3600 + mi * 60 + s);
  return true;
}

bool rtcWrite(time_t utc) {
  struct tm t;
  gmtime_r(&utc, &t);
  Wire.beginTransmission(PCF85063_ADDR);
  Wire.write(REG_SECONDS);
  Wire.write(dec2bcd(t.tm_sec));                 // writing seconds clears the OS bit
  Wire.write(dec2bcd(t.tm_min));
  Wire.write(dec2bcd(t.tm_hour));
  Wire.write(dec2bcd(t.tm_mday));
  Wire.write(t.tm_wday);
  Wire.write(dec2bcd(t.tm_mon + 1));
  Wire.write(dec2bcd(t.tm_year % 100));
  return Wire.endTransmission() == 0;
}
