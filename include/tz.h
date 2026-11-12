#pragma once

struct TzEntry {
  const char* id;
  const char* label;
  const char* posix;
};

const TzEntry* tzList(int* count);
const TzEntry* findTz(const char* id);
