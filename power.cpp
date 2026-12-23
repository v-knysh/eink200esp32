#include "power.h"
#include "config.h"
#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

// Set the output level and release the pin hold left over from deep sleep
static void outputAndRelease(int pin, int level) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, level);
  gpio_hold_dis((gpio_num_t)pin);
}

void powerInit() {
  outputAndRelease(BAT_CTRL, BAT_HOLD_ON);  // as early as possible, otherwise the board turns off on battery
  outputAndRelease(EPD_PWR, EPD_PWR_ON);
  outputAndRelease(EPD_RST, HIGH);          // RST was held HIGH during sleep so the panel keeps its RAM
  pinMode(BTN_BOOT, INPUT_PULLUP);
  analogReadResolution(12);
  delay(5);
}

float batteryVoltage() {
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(BAT_ADC);
  return (mv / 8) * 2 / 1000.0f;
}

int batteryPercent(float v) {
  int p = (int)((v - 3.30f) / (4.15f - 3.30f) * 100.0f);
  return constrain(p, 0, 100);
}

void powerDeepSleep(uint64_t sleepUs) {
  // Hold pin levels during sleep: battery power, panel power and panel RST
  gpio_hold_en((gpio_num_t)BAT_CTRL);
  gpio_hold_en((gpio_num_t)EPD_PWR);
  gpio_hold_en((gpio_num_t)EPD_RST);

  esp_sleep_enable_timer_wakeup(sleepUs);
  rtc_gpio_pullup_en((gpio_num_t)BTN_BOOT);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)BTN_BOOT, 0);  // BOOT button pressed = LOW

  Serial.flush();
  esp_deep_sleep_start();
}
