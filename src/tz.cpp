#include "tz.h"

#include <string.h>

// KEEP IN SYNC with data/engine.js timezones (id + label).
static const TzEntry kTz[] = {
    {"Europe/Paris", "Paris", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Brussels", "Bruxelles", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Zurich", "Zurich", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/London", "Londres", "GMT0BST,M3.5.0/1,M10.5.0"},
    {"Europe/Lisbon", "Lisbonne", "WET0WEST,M3.5.0/1,M10.5.0"},
    {"Europe/Madrid", "Madrid", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Berlin", "Berlin", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Rome", "Rome", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Amsterdam", "Amsterdam", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Africa/Algiers", "Alger", "CET-1"},
    {"America/Martinique", "Martinique", "AST4"},
    {"America/Guadeloupe", "Guadeloupe", "AST4"},
    {"America/Cayenne", "Guyane", "<-03>3"},
    {"Indian/Reunion", "La Réunion", "<+04>-4"},
    {"Indian/Mayotte", "Mayotte", "<+03>-3"},
    {"Pacific/Noumea", "Nouvelle-Calédonie", "<+11>-11"},
    {"Pacific/Tahiti", "Tahiti", "<-10>10"},
    {"America/Montreal", "Montréal", "EST5EDT,M3.2.0,M11.1.0"},
    {"America/New_York", "New York", "EST5EDT,M3.2.0,M11.1.0"},
    {"America/Los_Angeles", "Los Angeles", "PST8PDT,M3.2.0,M11.1.0"},
    {"UTC", "UTC", "UTC0"},
};

const TzEntry* tzList(int* count) {
  *count = (int)(sizeof(kTz) / sizeof(kTz[0]));
  return kTz;
}

const TzEntry* findTz(const char* id) {
  if (!id || !id[0]) return nullptr;
  int count = 0;
  const TzEntry* list = tzList(&count);
  for (int i = 0; i < count; i++) {
    if (strcmp(list[i].id, id) == 0) return &list[i];
  }
  return nullptr;
}
