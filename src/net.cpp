#include "net.h"

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <DNSServer.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <LittleFS.h>
#include <string.h>
#include <time.h>
#include <user_interface.h>

#include "config.h"
#include "leds.h"
#include "settings.h"
#include "textutil.h"
#include "tz.h"
#include "web.h"

RunMode gMode = RunMode::Portal;
char gApSsid[33] = "CanIWakeUp";
char gHostname[33] = "caniwakeup";

static DNSServer gDns;
static bool gDnsOn = false;

static void refreshHostname() {
  makeHostname(gSettings.name, gHostname, sizeof(gHostname));
}

static void radioBase() {
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.hostname(gHostname);
}

static void startSoftAp() {
  WiFi.mode(WIFI_AP_STA);
  radioBase();
  IPAddress ip(192, 168, 4, 1);
  WiFi.softAPConfig(ip, ip, IPAddress(255, 255, 255, 0));
  WiFi.softAP(gApSsid);
  if (gDnsOn) gDns.stop();
  gDns.start(53, "*", ip);
  gDnsOn = true;
}

static bool connectSta() {
  refreshHostname();
  WiFi.persistent(true);
  WiFi.setAutoReconnect(true);
  WiFi.mode(WIFI_STA);
  radioBase();
  WiFi.begin();
  if (WiFi.SSID().length() == 0) {
    Serial.println("Aucun Wi-Fi enregistré");
    return false;
  }
  Serial.print("Wi-Fi");
  for (int i = 0; i < 40; i++) {
    if (WiFi.status() == WL_CONNECTED) {
      Serial.print(" ");
      Serial.println(WiFi.localIP());
      return true;
    }
    wl_status_t status = WiFi.status();
    if ((status == WL_NO_SSID_AVAIL || status == WL_CONNECT_FAILED) && i > 3) break;
    uint8_t level = (i % 2 == 0) ? 28 : 0;
    ledsFill(level, level, level);
    delay(500);
    Serial.print(".");
  }
  Serial.println(" sans réseau");
  return false;
}

static void startClock() {
  gMode = RunMode::Clock;
  refreshHostname();
  applyTz();
  if (MDNS.begin(gHostname)) {
    MDNS.addService("http", "tcp", 80);
  } else {
    Serial.println("mDNS indisponible");
  }
  ArduinoOTA.setHostname(gHostname);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.begin();
  startClockServer();
  Serial.printf("http://%s.local\n", gHostname);
  Serial.println(WiFi.localIP());
  if (!LittleFS.exists("/index.html") || !LittleFS.exists("/engine.js")) {
    Serial.println("Interface absente. Lance : pio run -t uploadfs");
  }
}

static void startPortal() {
  gMode = RunMode::Portal;
  WiFi.disconnect(false);
  startSoftAp();
  startPortalServer();
  Serial.printf("Portail %s  http://192.168.4.1\n", gApSsid);
  if (!LittleFS.exists("/portal.html")) {
    Serial.println("Page portail absente. Lance : pio run -t uploadfs");
  }
}

void applyTz() {
  const TzEntry* tz = findTz(gSettings.tz);
  if (!tz) tz = findTz("Europe/Paris");
  if (!tz) return;
  configTzTime(tz->posix, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
}

bool tryJoin(const char* ssid, const char* pass, char* ip, size_t ipLen) {
  refreshHostname();
  WiFi.persistent(true);
  WiFi.setAutoReconnect(true);
  WiFi.mode(WIFI_AP_STA);
  radioBase();
  Serial.printf("Connexion à %s\n", ssid ? ssid : "");
  WiFi.begin(ssid, pass ? pass : "");
  for (int i = 0; i < 400; i++) {
    if (WiFi.status() == WL_CONNECTED) {
      String address = WiFi.localIP().toString();
      copyCStr(ip, ipLen, address.c_str());
      return true;
    }
    ledsShowThrottled();
    delay(50);
  }
  Serial.println("Échec Wi-Fi");
  WiFi.disconnect(false);
  startSoftAp();
  return false;
}

bool armPortal() {
  File file = LittleFS.open("/force_portal", "w");
  if (!file) return false;
  file.print("1");
  file.close();
  return true;
}

void factoryReset() {
  Serial.println("Effacement");
  ledsFill(170, 18, 18);
  LittleFS.remove("/config.json");
  LittleFS.remove("/force_portal");
  WiFi.persistent(false);
  WiFi.disconnect(true);
  struct station_config conf;
  memset(&conf, 0, sizeof(conf));
  wifi_station_set_config(&conf);
  ESP.eraseConfig();
  WiFi.persistent(true);
  delay(200);
  ESP.restart();
}

void netSetup() {
  snprintf(gApSsid, sizeof(gApSsid), "CanIWakeUp-%04X", ESP.getChipId() & 0xFFFF);
  bool force = false;
  if (LittleFS.exists("/force_portal")) {
    force = true;
    LittleFS.remove("/force_portal");
  }
  bool online = false;
  if (!force) online = connectSta();
  if (online) startClock();
  else startPortal();
}

void netLoop() {
  if (gMode == RunMode::Portal) {
    gDns.processNextRequest();
  } else {
    ArduinoOTA.handle();
    MDNS.update();
  }
  static uint32_t lastLog = 0;
  if (millis() - lastLog < 15000) return;
  lastLog = millis();
  if (gMode == RunMode::Portal) {
    Serial.printf("Portail %s  heap %lu\n", gApSsid, (unsigned long)ESP.getFreeHeap());
    return;
  }
  bool synced = time(nullptr) > 1600000000;
  Serial.printf("IP %s  rssi %d  heap %lu  heure %s\n", WiFi.localIP().toString().c_str(), WiFi.RSSI(),
                (unsigned long)ESP.getFreeHeap(), synced ? "ok" : "attente");
}
