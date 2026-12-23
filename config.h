#pragma once
// =====================================================================
//  Project settings: board pins, time zone, clock behaviour.
//  Wi-Fi credentials are in secrets.h
// =====================================================================

// ---------- Pins of Waveshare ESP32-S3-ePaper-1.54 V2 ----------
#define EPD_SCK    12
#define EPD_MOSI   13
#define EPD_CS     11
#define EPD_DC     10
#define EPD_RST     9
#define EPD_BUSY    8
#define EPD_PWR     6    // EPD3V3_EN — panel power
#define BAT_CTRL   17    // battery power hold
#define BAT_ADC     4    // 1:2 voltage divider
#define BTN_BOOT    0
#define I2C_SDA    47
#define I2C_SCL    48

// Active levels are not specified in the Waveshare docs.
// Blank screen -> try EPD_PWR_ON HIGH.
// Board turns off on battery -> try BAT_HOLD_ON LOW.
#define EPD_PWR_ON   LOW
#define BAT_HOLD_ON  HIGH

// ---------- I2C addresses ----------
#define PCF85063_ADDR 0x51
#define SHTC3_ADDR    0x70

// ---------- Time ----------
// Kyiv: EET (UTC+2), daylight saving EEST from the last Sunday of March to the last Sunday of October
#define TZ_INFO      "EET-2EEST,M3.5.0/3,M10.5.0/4"
#define NTP_SERVER1  "ua.pool.ntp.org"
#define NTP_SERVER2  "pool.ntp.org"
#define NTP_SERVER3  "time.google.com"
#define WIFI_TIMEOUT_MS   20000
#define NTP_TIMEOUT_MS    30000  // first SNTP request has a random delay up to ~5 s, retries every 15 s
#define SYNC_HOUR         3      // daily sync at 03:xx
#define SYNC_RETRY_WAKES  30     // if there is no valid time and sync failed — retry after N wake-ups (minutes)

// ---------- Display ----------
#define FULL_REFRESH_EVERY 60    // full refresh after this many partial ones (once an hour)

// ---------- Operating mode ----------
// 1 = deep sleep between minutes (power saving, for battery).
//     Serial Monitor shows almost nothing; to flash, hold BOOT while plugging in USB.
// 0 = board stays awake (handy for debugging).
#define USE_DEEP_SLEEP 1
