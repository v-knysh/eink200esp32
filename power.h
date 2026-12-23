#pragma once
#include <stdint.h>

// Power: battery hold, panel power, battery voltage, deep sleep.

void  powerInit();                      // call first in setup()
float batteryVoltage();                 // volts
int   batteryPercent(float volts);      // 0..100, rough estimate from Li-Ion voltage
void  powerDeepSleep(uint64_t sleepUs); // go to sleep; woken by timer or BOOT button
