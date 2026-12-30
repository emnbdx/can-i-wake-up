#include "storage.h"

#include <Arduino.h>
#include <LittleFS.h>
#include <stdio.h>
#include <string.h>

#include "leds.h"
#include "ring_math.h"
#include "textutil.h"
#include "tz.h"

Settings gSettings;

static const char* kConfigPath = "/config.json";
static char gError[180];

static const char* labelOf(const char* name) {
  return (name && name[0]) ? name : "Sans nom";
}

static void clearPeriod(Period* period) {
  memset(period, 0, sizeof(Period));
}

static void setDefaults() {
  memset(&gSettings, 0, sizeof(gSettings));
  copyCStr(gSettings.name, sizeof(gSettings.name), "Can I Wake Up");
  copyCStr(gSettings.tz, sizeof(gSettings.tz), "Europe/Paris");
  gSettings.rotation = 0;
  gSettings.reversed = false;
  gSettings.standalone = false;

  // KEEP IN SYNC with Wake.defaultPeriods() in data/engine.js.
  struct Seed {
    const char* name;
    const char* start;
    const char* end;
    const char* color;
    int brightness;
  };
  const Seed seeds[] = {
      {"Nuit", "20:00", "06:00", "#7C3AED", 10},
      {"Réveil", "06:00", "07:00", "#FF0000", 100},
      {"Lever", "07:00", "07:30", "#FF8000", 100},
      {"Debout", "07:30", "08:00", "#00FF00", 100},
  };
  gSettings.periodCount = (int)(sizeof(seeds) / sizeof(seeds[0]));
  for (int i = 0; i < gSettings.periodCount; i++) {
    Period* period = &gSettings.periods[i];
    clearPeriod(period);
    copyUtf8(period->name, sizeof(period->name), seeds[i].name);
    period->startMin = parseHHMM(seeds[i].start);
    period->endMin = parseHHMM(seeds[i].end);
    int r = 0, g = 0, b = 0;
    parseColor(seeds[i].color, &r, &g, &b);
    period->r = (uint8_t)r;
    period->g = (uint8_t)g;
    period->b = (uint8_t)b;
    period->brightness = (uint8_t)seeds[i].brightness;
  }
}

static void sortPeriods(Period* periods, int count) {
  for (int i = 1; i < count; i++) {
    Period key = periods[i];
    int j = i - 1;
    while (j >= 0 && periods[j].startMin > key.startMin) {
      periods[j + 1] = periods[j];
      j--;
    }
    periods[j + 1] = key;
  }
}

static bool readPeriods(JsonArray arr, Period* out, int* count, const char** error) {
  if (arr.size() > (size_t)kMaxPeriods) {
    *error = "12 plages maximum.";
    return false;
  }
  int n = 0;
  for (JsonObject item : arr) {
    Period period;
    clearPeriod(&period);
    copyUtf8(period.name, sizeof(period.name), item["name"] | "");
    trimAscii(period.name);
    period.startMin = parseHHMM(item["start"] | "");
    period.endMin = parseHHMM(item["end"] | "");
    if (period.startMin < 0 || period.endMin < 0) {
      *error = "Une heure est invalide.";
      return false;
    }
    int r = 0, g = 0, b = 0;
    if (!parseColor(item["color"] | "", &r, &g, &b)) {
      *error = "Une couleur est invalide.";
      return false;
    }
    if (item["brightness"].isNull()) {
      *error = "L'intensité doit être entre 0 et 100.";
      return false;
    }
    int brightness = item["brightness"].as<int>();
    if (brightness < 0 || brightness > 100) {
      *error = "L'intensité doit être entre 0 et 100.";
      return false;
    }
    period.r = (uint8_t)r;
    period.g = (uint8_t)g;
    period.b = (uint8_t)b;
    period.brightness = (uint8_t)brightness;
    out[n++] = period;
  }
  for (int i = 0; i < n; i++) {
    for (int j = i + 1; j < n; j++) {
      if (rangesOverlap(out[i].startMin, out[i].endMin, out[j].startMin, out[j].endMin)) {
        snprintf(gError, sizeof(gError), "« %.40s » chevauche « %.40s ».", labelOf(out[i].name),
                 labelOf(out[j].name));
        *error = gError;
        return false;
      }
    }
  }
  sortPeriods(out, n);
  *count = n;
  return true;
}

void configToJson(JsonDocument& doc) {
  doc["v"] = 1;
  doc["name"] = gSettings.name;
  doc["tz"] = gSettings.tz;
  doc["rotation"] = gSettings.rotation;
  doc["reversed"] = gSettings.reversed;
  doc["standalone"] = gSettings.standalone;
  JsonArray arr = doc["periods"].to<JsonArray>();
  for (int i = 0; i < gSettings.periodCount; i++) {
    const Period& period = gSettings.periods[i];
    JsonObject item = arr.add<JsonObject>();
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
  }
}

bool saveSettings() {
  File file = LittleFS.open(kConfigPath, "w");
  if (!file) return false;
  JsonDocument doc;
  configToJson(doc);
  size_t written = serializeJson(doc, file);
  file.close();
  return written > 0;
}

bool storageBegin() {
  if (LittleFS.begin()) return true;
  Serial.println("Formatage LittleFS");
  if (!LittleFS.format()) return false;
  return LittleFS.begin();
}

void loadSettings() {
  setDefaults();
  if (!LittleFS.exists(kConfigPath)) {
    if (!saveSettings()) Serial.println("Config d'usine non écrite");
    return;
  }
  File file = LittleFS.open(kConfigPath, "r");
  if (!file) {
    Serial.println("Config illisible");
    return;
  }
  char raw[4096];
  size_t n = file.readBytes(raw, sizeof(raw) - 1);
  bool tooBig = file.available();
  file.close();
  raw[n] = 0;
  if (tooBig || n == 0) {
    Serial.println("Config invalide, réglages d'usine en mémoire");
    return;
  }
  JsonDocument doc;
  if (deserializeJson(doc, raw)) {
    Serial.println("Config illisible, réglages d'usine en mémoire");
    return;
  }
  Settings next = gSettings;
  if (!doc["name"].isNull()) {
    copyUtf8(next.name, sizeof(next.name), doc["name"] | "");
    trimAscii(next.name);
    if (!next.name[0]) copyCStr(next.name, sizeof(next.name), "Can I Wake Up");
  }
  const char* tz = doc["tz"] | "";
  if (findTz(tz)) copyCStr(next.tz, sizeof(next.tz), tz);
  if (!doc["rotation"].isNull()) {
    int rotation = doc["rotation"].as<int>();
    if (rotation >= 0 && rotation < LED_COUNT) next.rotation = rotation;
  }
  if (!doc["reversed"].isNull()) next.reversed = doc["reversed"].as<bool>();
  if (!doc["standalone"].isNull()) next.standalone = doc["standalone"].as<bool>();
  if (!doc["periods"].isNull()) {
    if (!doc["periods"].is<JsonArray>()) {
      Serial.println("Plages invalides, réglages d'usine en mémoire");
      return;
    }
    const char* error = nullptr;
    int count = 0;
    Period periods[kMaxPeriods];
    if (!readPeriods(doc["periods"].as<JsonArray>(), periods, &count, &error)) {
      Serial.println(error ? error : "Plages refusées");
      return;
    }
    next.periodCount = count;
    for (int i = 0; i < kMaxPeriods; i++) {
      if (i < count) next.periods[i] = periods[i];
      else clearPeriod(&next.periods[i]);
    }
  }
  gSettings = next;
}

const char* applyScheduleJson(const char* json) {
  if (!json || !json[0]) return "Corps vide.";
  if (strlen(json) > 4000) return "Réglage trop volumineux.";
  JsonDocument doc;
  if (deserializeJson(doc, json)) return "Réglage illisible.";
  if (!doc["periods"].is<JsonArray>()) return "Il manque les plages.";
  Period periods[kMaxPeriods];
  int count = 0;
  const char* error = nullptr;
  if (!readPeriods(doc["periods"].as<JsonArray>(), periods, &count, &error)) return error;
  gSettings.periodCount = count;
  for (int i = 0; i < kMaxPeriods; i++) {
    if (i < count) gSettings.periods[i] = periods[i];
    else clearPeriod(&gSettings.periods[i]);
  }
  if (!saveSettings()) return "Enregistrement impossible.";
  return nullptr;
}

const char* applySettingsJson(const char* json, bool* restartName) {
  if (restartName) *restartName = false;
  if (!json || !json[0]) return "Corps vide.";
  JsonDocument doc;
  if (deserializeJson(doc, json)) return "Réglage illisible.";
  bool persist = false;
  if (!doc["name"].isNull()) {
    char next[kMaxNameBytes];
    copyUtf8(next, sizeof(next), doc["name"] | "");
    trimAscii(next);
    if (!next[0]) return "Le nom est vide.";
    if (strcmp(next, gSettings.name) != 0) {
      copyCStr(gSettings.name, sizeof(gSettings.name), next);
      if (restartName) *restartName = true;
      persist = true;
    }
  }
  if (!doc["tz"].isNull()) {
    const char* tz = doc["tz"] | "";
    if (!findTz(tz)) return "Fuseau inconnu.";
    if (strcmp(tz, gSettings.tz) != 0) {
      copyCStr(gSettings.tz, sizeof(gSettings.tz), tz);
      persist = true;
    }
  }
  if (!doc["rotation"].isNull()) {
    int rotation = doc["rotation"].as<int>();
    if (rotation < 0 || rotation >= LED_COUNT) return "Rotation invalide.";
    gSettings.rotation = rotation;
    persist = true;
  }
  if (!doc["reversed"].isNull()) {
    gSettings.reversed = doc["reversed"].as<bool>();
    persist = true;
  }
  if (!doc["calibrate"].isNull()) {
    gCalibrateUntil = doc["calibrate"].as<bool>() ? millis() + 60000 : 0;
  }
  if (persist && !saveSettings()) return "Enregistrement impossible.";
  return nullptr;
}

const char* setIdentity(const char* name, const char* tz) {
  if (!findTz(tz)) return "Fuseau inconnu.";
  char next[kMaxNameBytes];
  copyUtf8(next, sizeof(next), name ? name : "");
  trimAscii(next);
  if (!next[0]) return "Le nom est vide.";
  copyCStr(gSettings.name, sizeof(gSettings.name), next);
  copyCStr(gSettings.tz, sizeof(gSettings.tz), tz);
  if (!saveSettings()) return "Enregistrement impossible.";
  return nullptr;
}

bool setStandalone(bool on) {
  gSettings.standalone = on;
  return saveSettings();
}
