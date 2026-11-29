#pragma once

#include <stdint.h>
#include <time.h>

constexpr uint8_t nightCount = 8;

struct LightingNight {
  time_t lighting = 0;
  time_t sunrise = 0;
};

struct LightingSchedule {
  LightingNight nights[nightCount];
  char location[80] = {};
  char timeZone[48] = {};
  int year = 0;
};

// The device clock uses UTC. Hebcal supplies local timestamps with UTC offsets.
int scheduleYear(time_t now);
uint8_t activeNight(const LightingSchedule& schedule, time_t now);
const char* fetchSchedule(const char* zip, int year, LightingSchedule& schedule);
