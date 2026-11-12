#include "leds.h"

#include <Arduino.h>
#define FASTLED_INTERNAL
#include <FastLED.h>

#include <string.h>
#include <time.h>

#include "config.h"
#include "net.h"
#include "ring_math.h"
#include "settings.h"

CRGB gLeds[LED_COUNT];
uint32_t gIdentifyUntil = 0;
uint32_t gCalibrateUntil = 0;
bool gButtonHold = false;
uint32_t gButtonHoldStart = 0;

static uint32_t gLastShow = 0;
static bool gDebugOn = false;
static uint8_t gDebugLeds[LED_COUNT][3];

void debugOn() { gDebugOn = true; }

void debugOff() { gDebugOn = false; }

void debugClear() {
  gDebugOn = true;
  memset(gDebugLeds, 0, sizeof(gDebugLeds));
}

void debugPaint(int index, int r, int g, int b) {
  if (index < 0 || index >= LED_COUNT) return;
  gDebugOn = true;
  if (r < 0) r = 0;
  if (g < 0) g = 0;
  if (b < 0) b = 0;
  if (r > 255) r = 255;
  if (g > 255) g = 255;
  if (b > 255) b = 255;
  gDebugLeds[index][0] = (uint8_t)r;
  gDebugLeds[index][1] = (uint8_t)g;
  gDebugLeds[index][2] = (uint8_t)b;
}

void ledsBegin() {
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(gLeds, LED_COUNT);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MILLIAMPS);
  FastLED.setBrightness(255);
  FastLED.clear(true);
}

void ledsFill(uint8_t r, uint8_t g, uint8_t b) {
  fill_solid(gLeds, LED_COUNT, CRGB(r, g, b));
  FastLED.show();
}

void ledsBoot() {
  FastLED.clear();
  for (int i = 0; i < LED_COUNT; i++) {
    gLeds[i] = CRGB(70, 32, 120);
    FastLED.show();
    delay(18);
  }
  delay(140);
  FastLED.clear(true);
}

static void readClock(FrameInfo* info, int* nowMs) {
  info->synced = false;
  info->now[0] = 0;
  info->minutes = 0;
  info->seconds = 0;
  info->ms = 0;
  info->progress = 0;
  *nowMs = 0;
  time_t now = time(nullptr);
  if (now < 1600000000) return;
  struct tm parts;
  localtime_r(&now, &parts);
  static int lastSec = -1;
  static uint32_t marked = 0;
  if (parts.tm_sec != lastSec) {
    lastSec = parts.tm_sec;
    marked = millis();
  }
  uint32_t sub = millis() - marked;
  if (sub > 999) sub = 999;
  info->synced = true;
  info->minutes = parts.tm_hour * 60 + parts.tm_min;
  info->seconds = parts.tm_sec;
  info->ms = (int)sub;
  formatHHMM(info->minutes, info->now, (int)sizeof(info->now));
  *nowMs = info->minutes * 60000 + info->seconds * 1000 + info->ms;
}

static void paintAll(PixelColor* out, int r, int g, int b) {
  for (int i = 0; i < LED_COUNT; i++) {
    out[i].r = r;
    out[i].g = g;
    out[i].b = b;
  }
}

static void renderPortal(PixelColor* out) {
  uint8_t wave = sin8((millis() / 12) & 255);
  int level = 40 + (wave * 160) / 255;
  paintAll(out, scaleChannel(0x7C, 100, level * 1000 / 255), scaleChannel(0x3A, 100, level * 1000 / 255),
           scaleChannel(0xED, 100, level * 1000 / 255));
}

static void renderWait(PixelColor* out) {
  paintAll(out, 0, 0, 0);
  int index = (int)((millis() / 160) % LED_COUNT);
  out[index].r = 170;
  out[index].g = 90;
  out[index].b = 24;
}

static void renderHold(PixelColor* out, float hold) {
  if (hold < 0) hold = 0;
  if (hold > 1) hold = 1;
  int lit = (int)(hold * LED_COUNT + 0.001f);
  if (lit > LED_COUNT) lit = LED_COUNT;
  for (int i = 0; i < LED_COUNT; i++) {
    if (i < lit) {
      out[i].r = 170;
      out[i].g = 18;
      out[i].b = 18;
    } else {
      out[i].r = out[i].g = out[i].b = 0;
    }
  }
}

static void renderSchedule(PixelColor* out, FrameInfo* info, int nowMs) {
  if (!info->synced) {
    info->mode = "wait";
    info->active = false;
    info->periodIndex = -1;
    info->progress = 0;
    renderWait(out);
    return;
  }
  int index = -1;
  for (int i = 0; i < gSettings.periodCount; i++) {
    const Period& period = gSettings.periods[i];
    if (containsMs(period.startMin, period.endMin, nowMs)) {
      index = i;
      break;
    }
  }
  info->periodIndex = index;
  info->active = index >= 0;
  info->mode = "clock";
  if (index < 0) {
    info->progress = 0;
    paintAll(out, 0, 0, 0);
    return;
  }
  const Period& period = gSettings.periods[index];
  int duration = durationMin(period.startMin, period.endMin) * 60000;
  int elapsed = elapsedMs(period.startMin, period.endMin, nowMs);
  info->progress = duration > 0 ? (double)elapsed / (double)duration : 0;
  paintPeriod<LED_COUNT>(period.r, period.g, period.b, period.brightness, period.startMin, period.endMin, nowMs,
                         gSettings.rotation, gSettings.reversed, out);
}

void renderFrame(PixelColor* out, FrameInfo* info) {
  info->mode = "clock";
  info->synced = false;
  info->active = false;
  info->periodIndex = -1;
  info->progress = 0;
  info->minutes = 0;
  info->seconds = 0;
  info->ms = 0;
  info->hold = 0;
  info->now[0] = 0;
  paintAll(out, 0, 0, 0);

  int nowMs = 0;
  if (gMode == RunMode::Clock) readClock(info, &nowMs);

  if (gButtonHold) {
    float hold = (millis() - gButtonHoldStart) / (float)BUTTON_HOLD_MS;
    info->hold = hold;
    info->mode = "reset";
    renderHold(out, hold);
    return;
  }
  if (gDebugOn) {
    info->mode = "debug";
    for (int i = 0; i < LED_COUNT; i++) {
      out[i].r = gDebugLeds[i][0];
      out[i].g = gDebugLeds[i][1];
      out[i].b = gDebugLeds[i][2];
    }
    return;
  }
  if ((int32_t)(gIdentifyUntil - millis()) > 0) {
    info->mode = "identify";
    uint32_t left = gIdentifyUntil - millis();
    uint32_t elapsed = 2400 - left;
    bool on = ((elapsed / 350) % 2) == 0;
    if (on) paintAll(out, 210, 190, 150);
    return;
  }
  if (gMode == RunMode::Clock && (int32_t)(gCalibrateUntil - millis()) > 0) {
    info->mode = "calibrate";
    int phys = physicalIndex(0, LED_COUNT, gSettings.rotation, gSettings.reversed);
    out[phys].r = 220;
    out[phys].g = 196;
    out[phys].b = 150;
    return;
  }
  if (gMode == RunMode::Portal) {
    info->mode = "portal";
    renderPortal(out);
    return;
  }
  renderSchedule(out, info, nowMs);
}

static void showFrame() {
  PixelColor frame[LED_COUNT];
  FrameInfo info;
  renderFrame(frame, &info);
  for (int i = 0; i < LED_COUNT; i++) {
    gLeds[i] = CRGB((uint8_t)frame[i].r, (uint8_t)frame[i].g, (uint8_t)frame[i].b);
  }
  FastLED.show();
}

void ledsShowThrottled() {
  uint32_t now = millis();
  if (now - gLastShow < 30) return;
  gLastShow = now;
  showFrame();
}

void serviceButton() {
  static bool holding = false;
  static bool fired = false;
  bool down = digitalRead(BUTTON_PIN) == LOW;
  if (!down) {
    holding = false;
    fired = false;
    gButtonHold = false;
    return;
  }
  if (!holding) {
    holding = true;
    gButtonHoldStart = millis();
  }
  gButtonHold = true;
  if (!fired && millis() - gButtonHoldStart >= BUTTON_HOLD_MS) {
    fired = true;
    factoryReset();
  }
}
