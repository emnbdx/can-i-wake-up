#include <Arduino.h>

#include "config.h"
#include "leds.h"
#include "net.h"
#include "storage.h"
#include "web.h"

void setup() {
  Serial.begin(115200);
  delay(80);
  Serial.printf("\nCan I Wake Up %s\n", kFirmwareVersion);
  Serial.printf("Anneau WS2812, %d LED, data GPIO%d\n", LED_COUNT, LED_PIN);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  ledsBegin();
  ledsBoot();
  if (!storageBegin()) Serial.println("LittleFS indisponible");
  loadSettings();
  netSetup();
}

void loop() {
  webHandle();
  netLoop();
  serviceButton();
  ledsShowThrottled();
}
