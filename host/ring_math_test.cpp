#include "ring_math.h"
#include "textutil.h"

#include <cstdio>
#include <cstring>

static int fails = 0;

#define CHECK(cond)                                                                 \
  do {                                                                              \
    if (!(cond)) {                                                                  \
      std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);                   \
      fails++;                                                                      \
    }                                                                               \
  } while (0)

static int at(int hour, int minute, int second = 0, int ms = 0) {
  return ((hour * 60 + minute) * 60 + second) * 1000 + ms;
}

static void testClockMath() {
  CHECK(parseHHMM("20:00") == 20 * 60);
  CHECK(parseHHMM("06:00") == 6 * 60);
  CHECK(parseHHMM("07:30") == 7 * 60 + 30);
  CHECK(parseHHMM("7:30") == -1);
  CHECK(parseHHMM("24:00") == -1);
  CHECK(parseHHMM("12:60") == -1);
  char buf[6];
  formatHHMM(7 * 60 + 30, buf, 6);
  CHECK(std::strcmp(buf, "07:30") == 0);

  CHECK(durationMin(20 * 60, 6 * 60) == 600);
  CHECK(durationMin(6 * 60, 7 * 60) == 60);
  CHECK(durationMin(7 * 60, 7 * 60 + 30) == 30);
  CHECK(durationMin(7 * 60 + 30, 8 * 60) == 30);
  CHECK(durationMin(23 * 60, 0) == 60);
  CHECK(durationMin(0, 0) == 1440);

  CHECK(!containsMs(20 * 60, 6 * 60, at(6, 0)));
  CHECK(containsMs(6 * 60, 7 * 60, at(6, 0)));
  CHECK(!containsMs(6 * 60, 7 * 60, at(7, 0)));
  CHECK(containsMs(7 * 60, 7 * 60 + 30, at(7, 0)));
  CHECK(containsMs(7 * 60 + 30, 8 * 60, at(7, 30)));
  CHECK(!containsMs(7 * 60, 7 * 60 + 30, at(7, 30)));
  CHECK(!containsMs(20 * 60, 6 * 60, at(12, 0)));
  CHECK(containsMs(23 * 60, 0, at(23, 30)));
  CHECK(!containsMs(23 * 60, 0, at(0, 0)));
  CHECK(containsMs(20 * 60, 6 * 60, at(1, 0)));

  CHECK(!rangesOverlap(20 * 60, 6 * 60, 6 * 60, 7 * 60));
  CHECK(!rangesOverlap(6 * 60, 7 * 60, 7 * 60, 7 * 60 + 30));
  CHECK(!rangesOverlap(0, 12 * 60, 12 * 60, 0));
  CHECK(rangesOverlap(6 * 60, 7 * 60, 6 * 60 + 30, 8 * 60));
  CHECK(rangesOverlap(22 * 60, 2 * 60, 1 * 60, 3 * 60));
  CHECK(!rangesOverlap(22 * 60, 2 * 60, 3 * 60, 4 * 60));
  CHECK(rangesOverlap(0, 0, 10 * 60, 11 * 60));

  CHECK(elapsedMs(20 * 60, 6 * 60, at(1, 0)) == 5 * 3600000);
  CHECK(elapsedMs(20 * 60, 6 * 60, at(20, 0)) == 0);
  CHECK(elapsedMs(6 * 60, 7 * 60, at(6, 30)) == 30 * 60000);

  int levels[24];
  levelThousandths(9120000, 36000000, 24, levels);
  CHECK(levels[0] == 1000);
  CHECK(levels[5] == 1000);
  CHECK(levels[6] == 80);
  CHECK(levels[7] == 0);
  levelThousandths(18000000, 36000000, 24, levels);
  CHECK(levels[11] == 1000);
  CHECK(levels[12] == 0);

  CHECK(brightnessDuty(10) == 1);
  CHECK(brightnessDuty(40) == 16);
  CHECK(brightnessDuty(100) == 100);
  CHECK(scaleChannel(124, 10, 1000) == 1);
  CHECK(scaleChannel(58, 10, 1000) == 1);
  CHECK(scaleChannel(237, 10, 1000) == 2);
  CHECK(scaleChannel(124, 10, 80) == 0);
  CHECK(scaleChannel(58, 10, 80) == 0);
  CHECK(scaleChannel(237, 10, 80) == 0);
  CHECK(scaleChannel(255, 40, 1000) == 41);
  CHECK(scaleChannel(255, 100, 1000) == 255);
  CHECK(scaleChannel(255, 0, 1000) == 0);
  CHECK(scaleChannel(255, 1, 1000) == 1);
  CHECK(scaleChannel(255, 7, 1000) == 1);
  CHECK(scaleChannel(255, 1, 80) == 0);

  int r = 0, g = 0, b = 0;
  CHECK(parseColor("#7C3AED", &r, &g, &b));
  CHECK(r == 124 && g == 58 && b == 237);

  PixelColor pixels[24];
  paintPeriod<24>(124, 58, 237, 10, 20 * 60, 6 * 60, at(22, 32), 0, false, pixels);
  CHECK(pixels[5].r == 1 && pixels[5].g == 1 && pixels[5].b == 2);
  CHECK(pixels[6].r == 0 && pixels[6].g == 0 && pixels[6].b == 0);
  CHECK(pixels[7].r == 0 && pixels[7].g == 0 && pixels[7].b == 0);

  paintPeriod<24>(255, 59, 48, 100, 6 * 60, 7 * 60, at(6, 30), 0, false, pixels);
  CHECK(pixels[0].r == 255 && pixels[0].g == 59 && pixels[0].b == 48);
  CHECK(pixels[11].r == 255);
  CHECK(pixels[12].r == 0);

  paintPeriod<24>(255, 149, 0, 100, 7 * 60, 7 * 60 + 30, at(7, 15), 0, false, pixels);
  CHECK(pixels[0].r == 255 && pixels[11].r == 255 && pixels[12].r == 0);

  paintPeriod<24>(48, 209, 88, 100, 7 * 60 + 30, 8 * 60, at(8, 0), 0, false, pixels);
  CHECK(pixels[0].r == 0 && pixels[23].r == 0);
}

static void testIndex() {
  CHECK(physicalIndex(0, 24, 0, false) == 0);
  CHECK(physicalIndex(1, 24, 0, true) == 23);
  CHECK(physicalIndex(0, 24, 3, false) == 3);
  CHECK(physicalIndex(1, 24, 3, true) == 2);
  for (int rotation = 0; rotation < 24; rotation++) {
    for (int reversed = 0; reversed < 2; reversed++) {
      bool seen[24];
      for (int i = 0; i < 24; i++) seen[i] = false;
      for (int logical = 0; logical < 24; logical++) {
        int phys = physicalIndex(logical, 24, rotation, reversed == 1);
        CHECK(phys >= 0 && phys < 24);
        CHECK(!seen[phys]);
        seen[phys] = true;
      }
    }
  }
}

static void testText() {
  char host[33];
  makeHostname("Can I Wake Up", host, sizeof(host));
  CHECK(std::strcmp(host, "can-i-wake-up") == 0);
  makeHostname("Lampe du salon", host, sizeof(host));
  CHECK(std::strcmp(host, "lampe-du-salon") == 0);
  makeHostname("   ", host, sizeof(host));
  CHECK(std::strcmp(host, "caniwakeup") == 0);
  makeHostname("a  b", host, sizeof(host));
  CHECK(std::strcmp(host, "a-b") == 0);

  char name[49];
  copyUtf8(name, sizeof(name), "Réveil");
  CHECK(std::strcmp(name, "Réveil") == 0);
  copyUtf8(name, sizeof(name), "  Nuit \n");
  trimAscii(name);
  CHECK(std::strcmp(name, "Nuit") == 0);
}

int main() {
  testClockMath();
  testIndex();
  testText();
  if (fails) {
    std::printf("%d check(s) failed\n", fails);
    return 1;
  }
  std::printf("ring math ok\n");
  return 0;
}
