#pragma once

#include <ArduinoJson.h>

#include "settings.h"

bool storageBegin();
void loadSettings();
bool saveSettings();
void configToJson(JsonDocument& doc);
const char* applyScheduleJson(const char* json);
const char* applySettingsJson(const char* json, bool* restartName);
const char* setIdentity(const char* name, const char* tz);
bool setStandalone(bool on);
