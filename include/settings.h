#pragma once

#include <stdint.h>

#include "config.h"

struct Period {
  char name[kMaxNameBytes];
  int startMin;
  int endMin;
  uint8_t r;
  uint8_t g;
  uint8_t b;
  uint8_t brightness;
};

struct Settings {
  char name[kMaxNameBytes];
  char tz[kMaxTzBytes];
  int rotation;
  bool reversed;
  bool standalone;
  int periodCount;
  Period periods[kMaxPeriods];
};

extern Settings gSettings;
