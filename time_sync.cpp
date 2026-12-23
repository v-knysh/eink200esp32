#include "time_sync.h"
#include "config.h"
#include "secrets.h"
#include "rtc_clock.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_sntp.h>

// Set when we disconnect on purpose, so reason 8 (ASSOC_LEAVE) is not reported as an error
static volatile bool intentionalDisconnect = false;

// Diagnostics: why Wi-Fi disconnected (wifi_err_reason_t codes)
static void onWifiDisconnected(WiFiEvent_t, WiFiEventInfo_t info) {
  uint8_t r = info.wifi_sta_disconnected.reason;
  if (intentionalDisconnect && r == 8) return;
  const char *hint = "";
  switch (r) {
    case 2: case 15: case 204: case 205: hint = " (probably wrong password)"; break;
    case 201:                            hint = " (network not found: wrong SSID or 5 GHz?)"; break;
    case 202:                            hint = " (authentication failed)"; break;
    case 203:                            hint = " (association failed)"; break;
  }
  Serial.printf("[wifi] Disconnected, reason %u%s\n", r, hint);
}

// Set by the SNTP client when the time has actually been received
static volatile bool ntpSynced = false;
static void onNtpSync(struct timeval *) { ntpSynced = true; }

// Diagnostics: which networks the board can see
static void printVisibleNetworks() {
  Serial.println("[wifi] Scanning networks...");
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; i++) {
    Serial.printf("  %-32s  %4d dBm  channel %2d%s\n", WiFi.SSID(i).c_str(), WiFi.RSSI(i),
                  WiFi.channel(i), WiFi.SSID(i) == WIFI_SSID ? "   <-- yours" : "");
  }
  if (n <= 0) Serial.println("  nothing found");
  WiFi.scanDelete();
}

bool syncTimeFromNtp() {
  static bool handlerAdded = false;
  if (!handlerAdded) {
    WiFi.onEvent(onWifiDisconnected, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
    handlerAdded = true;
  }

  if (strcmp(WIFI_SSID, "your-ssid") == 0) {
    Serial.println("[sync] Wi-Fi not configured (secrets.h)");
    return false;
  }

  Serial.printf("[sync] Connecting to %s...\n", WIFI_SSID);
  intentionalDisconnect = false;
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_TIMEOUT_MS) delay(100);

  bool ok = false;
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[sync] Wi-Fi connected in %lu ms, IP %s, gateway %s, DNS %s\n",
                  millis() - start, WiFi.localIP().toString().c_str(),
                  WiFi.gatewayIP().toString().c_str(), WiFi.dnsIP().toString().c_str());

    // Diagnostics: can we resolve the NTP server name?
    IPAddress ntpIp;
    if (WiFi.hostByName(NTP_SERVER1, ntpIp))
      Serial.printf("[sync] DNS: %s -> %s\n", NTP_SERVER1, ntpIp.toString().c_str());
    else
      Serial.printf("[sync] DNS: failed to resolve %s\n", NTP_SERVER1);

    ntpSynced = false;
    sntp_set_time_sync_notification_cb(onNtpSync);
    configTzTime(TZ_INFO, NTP_SERVER1, NTP_SERVER2, NTP_SERVER3);
    start = millis();
    while (!ntpSynced && millis() - start < NTP_TIMEOUT_MS) delay(100);

    if (ntpSynced) {
      Serial.printf("[sync] NTP answered in %lu ms\n", millis() - start);
      time_t now;
      time(&now);
      ok = rtcWrite(now);
      Serial.printf("[sync] OK, RTC %s\n", ok ? "updated" : "NOT responding");
    } else {
      Serial.printf("[sync] NTP did not respond within %d ms (UDP port 123 blocked?)\n", NTP_TIMEOUT_MS);
    }
  } else {
    Serial.printf("[sync] Failed to connect to Wi-Fi (status %d)\n", WiFi.status());
    intentionalDisconnect = true;
    WiFi.disconnect();
    printVisibleNetworks();
  }

  intentionalDisconnect = true;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  return ok;
}
