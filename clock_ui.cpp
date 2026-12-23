#include "clock_ui.h"
#include "config.h"
#include <SPI.h>
#include <GxEPD2_BW.h>
#include <U8g2_for_Adafruit_GFX.h>

// 1.54" 200x200, SSD1681 controller
static GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(
  GxEPD2_154_D67(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

// U8g2 fonts with UTF-8 and Cyrillic support
static U8G2_FOR_ADAFRUIT_GFX fonts;

static const int W = 200;

static const char *DAYS[] = {
  "Неділя", "Понеділок", "Вівторок", "Середа", "Четвер", "П'ятниця", "Субота"};
static const char *MONTHS[] = {
  "січня", "лютого", "березня", "квітня", "травня", "червня",
  "липня", "серпня", "вересня", "жовтня", "листопада", "грудня"};

static void printCentered(const char *s, int baselineY) {
  int w = fonts.getUTF8Width(s);
  fonts.setCursor((W - w) / 2, baselineY);
  fonts.print(s);
}

static void drawBattery(int x, int y, int pct) {
  display.drawRect(x, y, 22, 12, GxEPD_BLACK);
  display.fillRect(x + 22, y + 3, 3, 6, GxEPD_BLACK);
  display.fillRect(x + 2, y + 2, 18 * pct / 100, 8, GxEPD_BLACK);
}

static void drawFrame(const ClockView &v) {
  char buf[40];
  display.fillScreen(GxEPD_WHITE);

  // --- Day of week ---
  fonts.setFont(u8g2_font_10x20_t_cyrillic);
  printCentered(v.timeValid ? DAYS[v.local.tm_wday] : "Час невідомий", 22);
  display.drawLine(8, 30, W - 8, 30, GxEPD_BLACK);

  // --- Big time ---
  fonts.setFont(u8g2_font_logisoso58_tn);
  if (v.timeValid) snprintf(buf, sizeof(buf), "%02d:%02d", v.local.tm_hour, v.local.tm_min);
  else             snprintf(buf, sizeof(buf), "--:--");
  printCentered(buf, 100);

  // --- Date ---
  fonts.setFont(u8g2_font_10x20_t_cyrillic);
  if (v.timeValid) {
    snprintf(buf, sizeof(buf), "%d %s %d",
             v.local.tm_mday, MONTHS[v.local.tm_mon], v.local.tm_year + 1900);
    printCentered(buf, 132);
  } else {
    printCentered("Налаштуй Wi-Fi", 132);
  }
  display.drawLine(8, 146, W - 8, 146, GxEPD_BLACK);

  // --- Bottom row: battery + climate ---
  fonts.setFont(u8g2_font_7x13_t_cyrillic);
  drawBattery(8, 156, v.batteryPct);
  snprintf(buf, sizeof(buf), "%d%%", v.batteryPct);
  fonts.setCursor(38, 167);
  fonts.print(buf);

  if (v.hasClimate) {
    snprintf(buf, sizeof(buf), "%.1f C %.0f%%", v.tempC, v.humidity);
    int w = fonts.getUTF8Width(buf);
    int x = W - 8 - w;
    fonts.setCursor(x, 167);
    fonts.print(buf);
    // degree sign before "C"
    int degX = x + fonts.getUTF8Width(String(v.tempC, 1).c_str()) + 2;
    display.drawCircle(degX, 158, 2, GxEPD_BLACK);
  }

  // --- Sync status ---
  fonts.setFont(u8g2_font_6x13_t_cyrillic);
  if (v.lastSync) {
    struct tm s;
    localtime_r(&v.lastSync, &s);
    snprintf(buf, sizeof(buf), "Синхр. %02d.%02d %02d:%02d",
             s.tm_mday, s.tm_mon + 1, s.tm_hour, s.tm_min);
  } else {
    snprintf(buf, sizeof(buf), "Без синхронізації");
  }
  printCentered(buf, 190);
}

void uiBegin(bool coldStart) {
  SPI.begin(EPD_SCK, -1, EPD_MOSI, EPD_CS);   // GxEPD2 will use these pins
  // initial=false after sleep: the panel remembers the previous frame, so partial refresh works
  display.init(0, coldStart, 2, false);
  display.setRotation(1);                      // 0 = 0°, 1 = 90°, 2 = 180°, 3 = 270° clockwise
  fonts.begin(display);
  fonts.setFontMode(1);
  fonts.setFontDirection(0);
  fonts.setForegroundColor(GxEPD_BLACK);
  fonts.setBackgroundColor(GxEPD_WHITE);
}

void uiDraw(const ClockView &v, bool fullRefresh) {
  if (fullRefresh) display.setFullWindow();
  else             display.setPartialWindow(0, 0, W, W);
  display.firstPage();
  do {
    drawFrame(v);
  } while (display.nextPage());
}

void uiSleep() {
  display.hibernate();
}
