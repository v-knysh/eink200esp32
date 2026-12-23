#pragma once

// Time sync via Wi-Fi + NTP. On success writes the time to the RTC
// and sets the ESP32 system time. Wi-Fi is turned off afterwards.
bool syncTimeFromNtp();
