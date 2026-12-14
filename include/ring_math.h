#pragma once

// Half-open circular day ranges. start == end means the full 24h.
// LED fill uses integer milliseconds so the firmware and the web preview match.
// Keep data/engine.js in sync with this file.

#include <stdint.h>

struct PixelColor {
  int r;
  int g;
  int b;
};

inline int roundToInt(double value) {
  if (value >= 0) return (int)(value + 0.5);
  return (int)(value - 0.5);
}

inline int parseHHMM(const char* text) {
  if (!text || text[0] == 0 || text[2] != ':' || text[5] != 0) return -1;
  for (int i = 0; i < 5; i++) {
    if (i == 2) continue;
    if (text[i] < '0' || text[i] > '9') return -1;
  }
  int hour = (text[0] - '0') * 10 + (text[1] - '0');
  int minute = (text[3] - '0') * 10 + (text[4] - '0');
  if (hour > 23 || minute > 59) return -1;
  return hour * 60 + minute;
}

inline void formatHHMM(int minute, char* out, int size) {
  if (size < 6) {
    if (size > 0) out[0] = 0;
    return;
  }
  if (minute < 0) minute = 0;
  minute %= 1440;
  int hour = minute / 60;
  int min = minute % 60;
  out[0] = (char)('0' + hour / 10);
  out[1] = (char)('0' + hour % 10);
  out[2] = ':';
  out[3] = (char)('0' + min / 10);
  out[4] = (char)('0' + min % 10);
  out[5] = 0;
}

inline bool parseColor(const char* text, int* r, int* g, int* b) {
  if (!text || text[0] != '#') return false;
  int digits[6];
  for (int i = 0; i < 6; i++) {
    char c = text[i + 1];
    if (c >= '0' && c <= '9') digits[i] = c - '0';
    else if (c >= 'a' && c <= 'f') digits[i] = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F') digits[i] = c - 'A' + 10;
    else return false;
  }
  if (text[7] != 0) return false;
  *r = digits[0] * 16 + digits[1];
  *g = digits[2] * 16 + digits[3];
  *b = digits[4] * 16 + digits[5];
  return true;
}

inline int durationMin(int startMin, int endMin) {
  if (startMin == endMin) return 1440;
  if (endMin > startMin) return endMin - startMin;
  return 1440 - startMin + endMin;
}

inline bool containsMin(int startMin, int endMin, int minute) {
  if (minute < 0 || minute >= 1440) return false;
  if (startMin == endMin) return true;
  if (startMin < endMin) return minute >= startMin && minute < endMin;
  return minute >= startMin || minute < endMin;
}

inline bool rangesOverlap(int startA, int endA, int startB, int endB) {
  if (startA == endA || startB == endB) return true;
  return containsMin(startA, endA, startB) || containsMin(startB, endB, startA);
}

inline int normalizeMs(int nowMs) {
  if (nowMs < 0) return 0;
  const int day = 86400000;
  if (nowMs >= day) nowMs %= day;
  return nowMs;
}

inline bool containsMs(int startMin, int endMin, int nowMs) {
  nowMs = normalizeMs(nowMs);
  if (startMin == endMin) return true;
  int start = startMin * 60000;
  int end = endMin * 60000;
  if (start < end) return nowMs >= start && nowMs < end;
  return nowMs >= start || nowMs < end;
}

inline int elapsedMs(int startMin, int endMin, int nowMs) {
  nowMs = normalizeMs(nowMs);
  int start = startMin * 60000;
  int duration = durationMin(startMin, endMin) * 60000;
  int elapsed;
  if (startMin < endMin) {
    elapsed = nowMs - start;
  } else if (startMin == endMin) {
    elapsed = nowMs - start;
    if (elapsed < 0) elapsed += 86400000;
  } else if (nowMs >= start) {
    elapsed = nowMs - start;
  } else {
    elapsed = (86400000 - start) + nowMs;
  }
  if (elapsed < 0) elapsed = 0;
  if (elapsed > duration) elapsed = duration;
  return elapsed;
}

inline void levelThousandths(int elapsed, int duration, int count, int* out) {
  if (count <= 0) return;
  if (duration <= 0) duration = 1;
  if (elapsed < 0) elapsed = 0;
  if (elapsed > duration) elapsed = duration;
  int64_t scaled = ((int64_t)elapsed * count * 1000) / duration;
  int full = (int)(scaled / 1000);
  int frac = (int)(scaled % 1000);
  for (int i = 0; i < count; i++) {
    if (i < full) out[i] = 1000;
    else if (i == full && full < count) out[i] = frac;
    else out[i] = 0;
  }
}

// WS2812 light is linear in the byte. Squaring the 0–100 setting makes
// Veilleuse (10) a night light (~1 %) and Douce (40) a soft glow (~16 %).
// Forte (100) stays full. Keep data/engine.js brightnessDuty in sync.
// The rounded duty hits 0 below 8, so scaleChannel keeps the fraction and
// never paints a finished LED black while the setting is above 0.
inline int brightnessDuty(int brightness) {
  if (brightness < 0) brightness = 0;
  if (brightness > 100) brightness = 100;
  return (brightness * brightness + 50) / 100;
}

inline int scaleChannel(int value, int brightness, int thousandths) {
  if (value < 0) value = 0;
  if (value > 255) value = 255;
  if (brightness < 0) brightness = 0;
  if (brightness > 100) brightness = 100;
  if (thousandths < 0) thousandths = 0;
  if (thousandths > 1000) thousandths = 1000;
  int n = (int)(((int64_t)value * brightness * brightness * thousandths + 5000000) / 10000000);
  if (n == 0 && brightness > 0 && thousandths == 1000 && value > 0) n = 1;
  if (n < 0) n = 0;
  if (n > 255) n = 255;
  return n;
}

inline int physicalIndex(int logical, int count, int rotation, bool reversed) {
  if (count <= 0) return 0;
  int index = reversed ? (rotation - logical) : (logical + rotation);
  index %= count;
  if (index < 0) index += count;
  return index;
}

template <int N>
inline void paintPeriod(int r, int g, int b, int brightness, int startMin, int endMin,
                        int nowMs, int rotation, bool reversed, PixelColor* out) {
  for (int i = 0; i < N; i++) {
    out[i].r = 0;
    out[i].g = 0;
    out[i].b = 0;
  }
  if (!containsMs(startMin, endMin, nowMs)) return;
  int duration = durationMin(startMin, endMin) * 60000;
  if (duration <= 0) return;
  int elapsed = elapsedMs(startMin, endMin, nowMs);
  int levels[N];
  levelThousandths(elapsed, duration, N, levels);
  for (int logical = 0; logical < N; logical++) {
    if (levels[logical] <= 0) continue;
    int phys = physicalIndex(logical, N, rotation, reversed);
    if (phys < 0 || phys >= N) continue;
    out[phys].r = scaleChannel(r, brightness, levels[logical]);
    out[phys].g = scaleChannel(g, brightness, levels[logical]);
    out[phys].b = scaleChannel(b, brightness, levels[logical]);
  }
}
