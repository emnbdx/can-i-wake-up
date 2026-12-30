#include "web.h"

#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "leds.h"
#include "net.h"
#include "ring_math.h"
#include "settings.h"
#include "storage.h"
#include "textutil.h"
#include "tz.h"

static ESP8266WebServer server(80);
static char gJson[3584];
static void sendIndex();

static const char FALLBACK_INDEX[] PROGMEM = R"HTML(
<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Can I Wake Up</title>
<body style="font-family:sans-serif;background:#12100e;color:#f3ecdf;padding:24px">
<h1>Can I Wake Up</h1>
<p>Interface non installée. Depuis l'ordinateur du flash : <code>pio run -t uploadfs</code></p>
</body>
)HTML";

static const char FALLBACK_PORTAL[] PROGMEM = R"HTML(
<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Can I Wake Up</title>
<body style="font-family:sans-serif;background:#12100e;color:#f3ecdf;max-width:28rem;margin:auto;padding:24px">
<h1>Connecter la lampe</h1>
<p>Page de secours. <code>pio run -t uploadfs</code> installe l'interface complète.</p>
<label>Wi-Fi<br><input id="ssid"></label><br>
<label>Mot de passe<br><input id="password" type="password"></label><br>
<label>Nom<br><input id="name" value="Can I Wake Up"></label><br>
<button id="go">Connecter</button>
<p id="msg"></p>
<script>
document.getElementById("go").onclick = async function () {
  var msg = document.getElementById("msg");
  msg.textContent = "Connexion… reste sur cette page.";
  try {
    var res = await fetch("/api/connect", {method:"POST", headers:{"Content-Type":"application/json"},
      body: JSON.stringify({ssid: document.getElementById("ssid").value, password: document.getElementById("password").value, name: document.getElementById("name").value, tz: "Europe/Paris"})});
    var data = await res.json();
    if (!res.ok) throw new Error(data.error || "Échec");
    msg.textContent = "En ligne. Rejoins le Wi-Fi de la maison puis ouvre http://" + data.ip;
  } catch (e) {
    msg.textContent = (e && e.message) ? e.message : "Réseau coupé. Si la lampe a redémarré, rejoins le Wi-Fi de la maison.";
  }
};
</script>
</body>
)HTML";

static void sendJson(int code, const char* json, bool closeConn) {
  server.sendHeader("Cache-Control", "no-store");
  if (closeConn) server.sendHeader("Connection", "close");
  server.send(code, "application/json", json);
}

static void sendError(int code, const char* message) {
  JsonDocument doc;
  doc["ok"] = false;
  doc["error"] = message ? message : "Erreur";
  char buf[320];
  serializeJson(doc, buf, sizeof(buf));
  sendJson(code, buf, false);
}

static bool sendDoc(JsonDocument& doc, bool closeConn) {
  size_t n = serializeJson(doc, gJson, sizeof(gJson));
  if (n == 0 || n >= sizeof(gJson)) {
    sendError(500, "Réponse trop grande.");
    return false;
  }
  sendJson(200, gJson, closeConn);
  return true;
}

static void finishRestart() {
  server.client().flush();
  delay(700);
  ESP.restart();
}

static void sendConfig(bool closeConn) {
  JsonDocument doc;
  configToJson(doc);
  doc["ok"] = true;
  char host[33];
  makeHostname(gSettings.name, host, sizeof(host));
  doc["hostname"] = host;
  sendDoc(doc, closeConn);
}

static void sendFile(const char* path, const char* type, const char* fallback) {
  server.sendHeader("Cache-Control", "no-store");
  if (LittleFS.exists(path)) {
    File file = LittleFS.open(path, "r");
    if (file) {
      server.streamFile(file, type);
      file.close();
      return;
    }
  }
  if (fallback) server.send_P(200, PSTR("text/html; charset=utf-8"), fallback);
  else server.send(404, "text/plain; charset=utf-8", "missing");
}

static String readBody() {
  if (!server.hasArg("plain")) return "";
  return server.arg("plain");
}

static void handleMeta() {
  JsonDocument doc;
  doc["product"] = "Can I Wake Up";
  doc["version"] = kFirmwareVersion;
  doc["ledCount"] = LED_COUNT;
  doc["ap"] = gApSsid;
  JsonArray zones = doc["timezones"].to<JsonArray>();
  int count = 0;
  const TzEntry* list = tzList(&count);
  for (int i = 0; i < count; i++) {
    JsonObject zone = zones.add<JsonObject>();
    zone["id"] = list[i].id;
    zone["label"] = list[i].label;
  }
  sendDoc(doc, false);
}

static void handleState() {
  PixelColor frame[LED_COUNT];
  FrameInfo info;
  renderFrame(frame, &info);
  JsonDocument doc;
  doc["ok"] = true;
  doc["mode"] = info.mode ? info.mode : "clock";
  doc["synced"] = info.synced;
  doc["now"] = info.now;
  doc["minutes"] = info.minutes;
  doc["seconds"] = info.seconds;
  doc["ms"] = info.ms;
  doc["progress"] = info.progress;
  doc["hold"] = info.hold;
  doc["active"] = info.active;
  if (info.active && info.periodIndex >= 0 && info.periodIndex < gSettings.periodCount) {
    const Period& period = gSettings.periods[info.periodIndex];
    JsonObject item = doc["period"].to<JsonObject>();
    item["name"] = period.name;
    char clock[6];
    formatHHMM(period.startMin, clock, sizeof(clock));
    item["start"] = clock;
    formatHHMM(period.endMin, clock, sizeof(clock));
    item["end"] = clock;
    char color[8];
    snprintf(color, sizeof(color), "#%02X%02X%02X", period.r, period.g, period.b);
    item["color"] = color;
    item["brightness"] = period.brightness;
  } else {
    doc["period"] = nullptr;
    if (info.synced) {
      int nowMin = info.minutes;
      int best = 100000;
      int next = -1;
      for (int i = 0; i < gSettings.periodCount; i++) {
        if (containsMin(gSettings.periods[i].startMin, gSettings.periods[i].endMin, nowMin)) continue;
        int wait = (gSettings.periods[i].startMin - nowMin + 1440) % 1440;
        if (wait == 0) continue;
        if (wait < best) {
          best = wait;
          next = i;
        }
      }
      if (next >= 0) {
        JsonObject item = doc["next"].to<JsonObject>();
        item["name"] = gSettings.periods[next].name;
        char clock[6];
        formatHHMM(gSettings.periods[next].startMin, clock, sizeof(clock));
        item["start"] = clock;
      }
    }
  }
  JsonArray leds = doc["leds"].to<JsonArray>();
  for (int i = 0; i < LED_COUNT; i++) {
    char color[8];
    snprintf(color, sizeof(color), "#%02X%02X%02X", frame[i].r, frame[i].g, frame[i].b);
    leds.add(color);
  }
  doc["rotation"] = gSettings.rotation;
  doc["reversed"] = gSettings.reversed;
  doc["name"] = gSettings.name;
  char host[33];
  makeHostname(gSettings.name, host, sizeof(host));
  doc["hostname"] = host;
  doc["version"] = kFirmwareVersion;
  doc["standalone"] = gSettings.standalone;
  doc["apOpen"] = apIsOpen();
  doc["apLeft"] = apSecondsLeft();
  if (gMode == RunMode::Clock && !gSettings.standalone) {
    doc["ip"] = WiFi.localIP().toString();
    doc["ssid"] = WiFi.SSID();
    doc["rssi"] = WiFi.RSSI();
  } else {
    doc["ip"] = WiFi.softAPIP().toString();
    doc["ssid"] = "";
    doc["rssi"] = 0;
  }
  sendDoc(doc, false);
}

static void handleSchedulePost() {
  String body = readBody();
  const char* error = applyScheduleJson(body.c_str());
  if (error) sendError(400, error);
  else sendConfig(false);
}

static void handleSettingsPost() {
  String body = readBody();
  bool restart = false;
  const char* error = applySettingsJson(body.c_str(), &restart);
  if (error) {
    sendError(400, error);
    return;
  }
  JsonDocument incoming;
  if (!deserializeJson(incoming, body) && !incoming["tz"].isNull()) applyTz();
  sendConfig(restart);
  if (restart) finishRestart();
}

static void handleDebug() {
  String body = readBody();
  JsonDocument doc;
  if (deserializeJson(doc, body) || doc["on"].isNull()) {
    sendError(400, "JSON invalide.");
    return;
  }
  if (!doc["on"].as<bool>()) {
    debugOff();
    sendJson(200, "{\"ok\":true}", false);
    return;
  }
  debugOn();
  if (doc["clear"].as<bool>()) debugClear();
  if (!doc["index"].isNull()) {
    int index = doc["index"].as<int>();
    int r = 0, g = 0, b = 0;
    if (index < 0 || index >= LED_COUNT || !parseColor(doc["color"] | "", &r, &g, &b)) {
      sendError(400, "LED ou couleur invalide.");
      return;
    }
    debugPaint(index, r, g, b);
  }
  sendJson(200, "{\"ok\":true}", false);
}

static void handleIdentify() {
  gIdentifyUntil = millis() + 2400;
  sendJson(200, "{\"ok\":true}", false);
}

static void handlePortalSwitch() {
  if (!armPortal()) {
    sendError(500, "Impossible d'ouvrir le portail.");
    return;
  }
  sendJson(200, "{\"ok\":true}", true);
  finishRestart();
}

static void handleFactory() {
  String body = readBody();
  JsonDocument doc;
  if (deserializeJson(doc, body) || !doc["confirm"].as<bool>()) {
    sendError(400, "Confirmation manquante.");
    return;
  }
  sendJson(200, "{\"ok\":true}", true);
  server.client().flush();
  delay(250);
  factoryReset();
}

static void handleScan() {
  int found = WiFi.scanNetworks(false, true);
  struct Item {
    char ssid[33];
    int rssi;
    bool open;
  };
  Item items[16];
  int count = 0;
  if (found > 0) {
    for (int i = 0; i < found && i < 40; i++) {
      String ssid = WiFi.SSID(i);
      if (ssid.length() == 0 || ssid.length() > 32) continue;
      int rssi = WiFi.RSSI(i);
      bool open = WiFi.encryptionType(i) == ENC_TYPE_NONE;
      int slot = -1;
      for (int j = 0; j < count; j++) {
        if (strcmp(items[j].ssid, ssid.c_str()) == 0) slot = j;
      }
      if (slot >= 0) {
        if (rssi > items[slot].rssi) {
          items[slot].rssi = rssi;
          items[slot].open = open;
        }
        continue;
      }
      if (count >= 16) continue;
      copyCStr(items[count].ssid, sizeof(items[count].ssid), ssid.c_str());
      items[count].rssi = rssi;
      items[count].open = open;
      count++;
    }
  }
  WiFi.scanDelete();
  for (int i = 1; i < count; i++) {
    Item key = items[i];
    int j = i - 1;
    while (j >= 0 && items[j].rssi < key.rssi) {
      items[j + 1] = items[j];
      j--;
    }
    items[j + 1] = key;
  }
  JsonDocument doc;
  doc["ok"] = true;
  JsonArray arr = doc["networks"].to<JsonArray>();
  for (int i = 0; i < count; i++) {
    JsonObject item = arr.add<JsonObject>();
    item["ssid"] = items[i].ssid;
    item["rssi"] = items[i].rssi;
    item["open"] = items[i].open;
  }
  sendDoc(doc, false);
}

static void handleConnect() {
  String body = readBody();
  JsonDocument doc;
  if (deserializeJson(doc, body)) {
    sendError(400, "Réglage illisible.");
    return;
  }
  const char* ssid = doc["ssid"] | "";
  const char* pass = doc["password"] | "";
  const char* name = doc["name"] | "";
  const char* tz = doc["tz"] | "";
  if (!ssid[0]) {
    sendError(400, "Choisis un réseau.");
    return;
  }
  if (strlen(ssid) > 32) {
    sendError(400, "Nom de réseau trop long.");
    return;
  }
  if (strlen(pass) > 64) {
    sendError(400, "Mot de passe trop long.");
    return;
  }
  if (!name[0]) name = gSettings.name;
  if (!tz[0]) tz = gSettings.tz;
  char ssidBuf[33];
  char passBuf[65];
  copyCStr(ssidBuf, sizeof(ssidBuf), ssid);
  copyCStr(passBuf, sizeof(passBuf), pass);
  const char* error = setIdentity(name, tz);
  if (error) {
    sendError(400, error);
    return;
  }
  char ip[16];
  ip[0] = 0;
  if (!tryJoin(ssidBuf, passBuf, ip, sizeof(ip))) {
    sendError(400, "Impossible de rejoindre ce réseau. Vérifie le mot de passe.");
    return;
  }
  if (!setStandalone(false)) {
    sendError(500, "Enregistrement impossible.");
    return;
  }
  char host[33];
  makeHostname(gSettings.name, host, sizeof(host));
  JsonDocument res;
  res["ok"] = true;
  res["ip"] = ip;
  res["hostname"] = host;
  char buf[192];
  serializeJson(res, buf, sizeof(buf));
  sendJson(200, buf, true);
  finishRestart();
}

static void handleStandalone() {
  String body = readBody();
  JsonDocument doc;
  if (deserializeJson(doc, body)) {
    sendError(400, "Réglage illisible.");
    return;
  }
  const char* name = doc["name"] | "";
  const char* tz = doc["tz"] | "";
  if (!name[0]) name = gSettings.name;
  if (!tz[0]) tz = gSettings.tz;
  const char* error = setIdentity(name, tz);
  if (error) {
    sendError(400, error);
    return;
  }
  if (!setStandalone(true)) {
    sendError(500, "Enregistrement impossible.");
    return;
  }
  sendJson(200, "{\"ok\":true}", true);
  finishRestart();
}

static void handleTime() {
  if (!gSettings.standalone) {
    sendError(400, "L'heure vient du réseau.");
    return;
  }
  String body = readBody();
  JsonDocument doc;
  if (deserializeJson(doc, body) || doc["epoch"].isNull()) {
    sendError(400, "Heure invalide.");
    return;
  }
  long epoch = doc["epoch"].as<long>();
  if (!setClockEpoch(epoch)) {
    sendError(400, "Heure invalide.");
    return;
  }
  sendJson(200, "{\"ok\":true}", false);
}

static void sendPortal() {
  sendFile("/portal.html", "text/html; charset=utf-8", FALLBACK_PORTAL);
}

static void sendIndex() {
  sendFile("/index.html", "text/html; charset=utf-8", FALLBACK_INDEX);
}

static void handleNotFound() {
  if (gMode == RunMode::Portal) {
    sendPortal();
    return;
  }
  if (gSettings.standalone && apIsOpen()) {
    sendIndex();
    return;
  }
  server.send(404, "application/json", "{\"ok\":false,\"error\":\"Introuvable.\"}");
}

static void registerShared() {
  server.on("/api/meta", HTTP_GET, handleMeta);
  server.on("/health", HTTP_GET, []() { server.send(200, "text/plain", "ok"); });
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204); });
  server.onNotFound(handleNotFound);
}

void startPortalServer() {
  server.on("/", HTTP_GET, sendPortal);
  server.on("/generate_204", HTTP_GET, sendPortal);
  server.on("/gen_204", HTTP_GET, sendPortal);
  server.on("/hotspot-detect.html", HTTP_GET, sendPortal);
  server.on("/library/test/success.html", HTTP_GET, sendPortal);
  server.on("/connecttest.txt", HTTP_GET, sendPortal);
  server.on("/ncsi.txt", HTTP_GET, sendPortal);
  server.on("/fwlink", HTTP_GET, sendPortal);
  server.on("/redirect", HTTP_GET, sendPortal);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/connect", HTTP_POST, handleConnect);
  server.on("/api/standalone", HTTP_POST, handleStandalone);
  registerShared();
  server.begin();
}

void startClockServer() {
  server.on("/", HTTP_GET, sendIndex);
  server.on("/index.html", HTTP_GET, sendIndex);
  server.on("/generate_204", HTTP_GET, sendIndex);
  server.on("/gen_204", HTTP_GET, sendIndex);
  server.on("/hotspot-detect.html", HTTP_GET, sendIndex);
  server.on("/library/test/success.html", HTTP_GET, sendIndex);
  server.on("/connecttest.txt", HTTP_GET, sendIndex);
  server.on("/ncsi.txt", HTTP_GET, sendIndex);
  server.on("/fwlink", HTTP_GET, sendIndex);
  server.on("/engine.js", HTTP_GET, []() { sendFile("/engine.js", "application/javascript", nullptr); });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/schedule", HTTP_GET, []() { sendConfig(false); });
  server.on("/api/schedule", HTTP_POST, handleSchedulePost);
  server.on("/api/settings", HTTP_POST, handleSettingsPost);
  server.on("/api/time", HTTP_POST, handleTime);
  server.on("/api/identify", HTTP_POST, handleIdentify);
  server.on("/api/debug", HTTP_POST, handleDebug);
  server.on("/api/portal", HTTP_POST, handlePortalSwitch);
  server.on("/api/factory", HTTP_POST, handleFactory);
  registerShared();
  server.begin();
}

void webHandle() { server.handleClient(); }
