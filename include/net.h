#pragma once

#include <stddef.h>
#include <stdint.h>

enum class RunMode : uint8_t { Portal, Clock };

extern RunMode gMode;
extern char gApSsid[33];
extern char gHostname[33];

void netSetup();
void netLoop();
void applyTz();
bool setClockEpoch(long epoch);
bool apIsOpen();
int apSecondsLeft();
bool tryJoin(const char* ssid, const char* pass, char* ip, size_t ipLen);
bool armPortal();
void forgetWifi();
void factoryReset();
