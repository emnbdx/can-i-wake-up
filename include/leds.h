#pragma once

#include <stdint.h>

#include "ring_math.h"

struct FrameInfo {
  const char* mode;
  bool synced;
  bool active;
  int periodIndex;
  double progress;
  int minutes;
  int seconds;
  int ms;
  float hold;
  char now[6];
};

extern uint32_t gIdentifyUntil;
extern uint32_t gCalibrateUntil;
extern bool gButtonHold;
extern uint32_t gButtonHoldStart;

void ledsBegin();
void ledsBoot();
void ledsShowThrottled();
void ledsFill(uint8_t r, uint8_t g, uint8_t b);
void serviceButton();
void renderFrame(PixelColor* out, FrameInfo* info);
void debugOn();
void debugOff();
void debugClear();
void debugPaint(int index, int r, int g, int b);
