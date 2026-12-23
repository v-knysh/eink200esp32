#include "sensor_shtc3.h"
#include "config.h"
#include <Arduino.h>
#include <Wire.h>

static bool sendCommand(uint16_t cmd) {
  Wire.beginTransmission(SHTC3_ADDR);
  Wire.write(cmd >> 8);
  Wire.write(cmd & 0xFF);
  return Wire.endTransmission() == 0;
}

bool shtc3Read(float &tempC, float &humidity) {
  if (!sendCommand(0x3517)) return false;        // wakeup
  delay(1);
  if (!sendCommand(0x7866)) return false;        // measure: T first, normal mode
  delay(15);
  if (Wire.requestFrom(SHTC3_ADDR, 6) != 6) return false;
  uint16_t rawT = (Wire.read() << 8) | Wire.read(); Wire.read();  // third byte is CRC
  uint16_t rawH = (Wire.read() << 8) | Wire.read(); Wire.read();
  sendCommand(0xB098);                           // sleep

  tempC    = -45.0f + 175.0f * rawT / 65536.0f;
  humidity = 100.0f * rawH / 65536.0f;
  return true;
}
