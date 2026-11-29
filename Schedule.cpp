#include "Schedule.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>

#include "HebcalTrust.h"

namespace {
constexpr char hebcalBase[] = "https://www.hebcal.com";
constexpr time_t daySeconds = 86400;

const char* fetchJson(const String& path, const char* zip, const JsonDocument& filter,
                      JsonDocument& result) {
  static const BearSSL::X509List roots(hebcalRoots);
  BearSSL::WiFiClientSecure client;
  client.setTrustAnchors(&roots);
  client.setTimeout(4500);
  HTTPClient http;
  http.setTimeout(4500);
  // A plain response stream lets us parse only the fields we need on the ESP8266.
  http.useHTTP10(true);
  if (!http.begin(client, String(hebcalBase) + path + "&zip=" + zip)) {
    return "Could not start the Hebcal request.";
  }
  const int status = http.GET();
  const char* error = nullptr;
  if (status == 400 || status == 404) {
    error = "Hebcal could not find a schedule for this ZIP code.";
  } else if (status != 200) {
    error = "Could not reach Hebcal. The board will retry.";
  } else if (deserializeJson(result, http.getStream(), DeserializationOption::Filter(filter))) {
    error = "Could not read the timing data from Hebcal. The board will retry.";
  }
  http.end();
  return error;
}

bool readTimestamp(const char* text, time_t& utc, time_t* localMidnight = nullptr) {
  if (!text) {
    return false;
  }
  const size_t length = strlen(text);
  if ((length != 20 && length != 25) || text[4] != '-' || text[7] != '-' ||
      text[10] != 'T' || text[13] != ':' || text[16] != ':') {
    return false;
  }
  int year, month, day, hours, minutes, seconds;
  if (sscanf(text, "%4d-%2d-%2dT%2d:%2d:%2d", &year, &month, &day, &hours, &minutes,
             &seconds) != 6 || year < 2020 || month < 1 || month > 12 || day < 1 ||
      day > 31 || hours < 0 || hours > 23 || minutes < 0 || minutes > 59 ||
      seconds < 0 || seconds > 59) {
    return false;
  }

  int offset = 0;
  if (length == 25) {
    int offsetHours, offsetMinutes;
    if ((text[19] != '-' && text[19] != '+') || text[22] != ':' ||
        sscanf(text + 20, "%2d:%2d", &offsetHours, &offsetMinutes) != 2 ||
        offsetHours < 0 || offsetHours > 14 || offsetMinutes < 0 || offsetMinutes > 59) {
      return false;
    }
    offset = (offsetHours * 3600 + offsetMinutes * 60) * (text[19] == '-' ? -1 : 1);
  } else if (text[19] != 'Z') {
    return false;
  }

  tm date = {};
  date.tm_year = year - 1900;
  date.tm_mon = month - 1;
  date.tm_mday = day;
  const time_t midnight = mktime(&date);
  if (midnight < 0 || date.tm_mday != day) {
    return false;
  }
  if (localMidnight) {
    *localMidnight = midnight;
  }
  utc = midnight + hours * 3600 + minutes * 60 + seconds - offset;
  return true;
}

uint8_t candleCount(const char* title) {
  constexpr char prefix[] = "Chanukah: ";
  constexpr size_t size = sizeof(prefix) - 1;
  if (strncmp(title, prefix, size) != 0 || title[size] < '1' || title[size] > '8') {
    return 0;
  }
  const uint8_t count = title[size] - '0';
  return strcmp(title + size + 1, count == 1 ? " Candle" : " Candles") == 0 ? count : 0;
}

bool dateText(time_t midnight, char (&date)[11]) {
  tm day = {};
  return gmtime_r(&midnight, &day) && strftime(date, sizeof(date), "%Y-%m-%d", &day) == 10;
}

const char* fetchLighting(const char* zip, int year, LightingSchedule& candidate,
                          time_t (&morningDates)[nightCount]) {
  char path[130];
  snprintf(path, sizeof(path), "/hebcal?v=1&cfg=json&geo=zip&min=on&c=on"
           "&start=%d-11-20&end=%d-01-10", year, year + 1);
  JsonDocument filter;
  filter["location"]["title"] = true;
  filter["location"]["tzid"] = true;
  filter["items"][0]["title"] = true;
  filter["items"][0]["date"] = true;
  JsonDocument result;
  if (const char* error = fetchJson(path, zip, filter, result)) {
    return error;
  }
  const char* zone = result["location"]["tzid"] | "";
  const char* location = result["location"]["title"] | "";
  if (!*zone || strlen(zone) >= sizeof(candidate.timeZone) || !*location) {
    return "Hebcal did not return a location for this ZIP code.";
  }
  strlcpy(candidate.timeZone, zone, sizeof(candidate.timeZone));
  strlcpy(candidate.location, location, sizeof(candidate.location));

  for (JsonObjectConst event : result["items"].as<JsonArrayConst>()) {
    const uint8_t count = candleCount(event["title"] | "");
    if (count == 0) {
      continue;
    }
    time_t localMidnight;
    LightingNight& night = candidate.nights[count - 1];
    if (night.lighting || !readTimestamp(event["date"] | "", night.lighting, &localMidnight)) {
      return "Hebcal returned an unexpected candle-lighting time.";
    }
    morningDates[count - 1] = localMidnight + daySeconds;
  }
  for (uint8_t i = 0; i < nightCount; ++i) {
    if (!candidate.nights[i].lighting || (i > 0 && morningDates[i] != morningDates[i - 1] + daySeconds)) {
      return "Hebcal did not return all eight candle-lighting times.";
    }
  }
  return nullptr;
}

const char* fetchSunrises(const char* zip, LightingSchedule& candidate,
                          const time_t (&morningDates)[nightCount]) {
  char start[11], end[11];
  if (!dateText(morningDates[0], start) || !dateText(morningDates[nightCount - 1], end)) {
    return "Could not determine the dates for sunrise.";
  }
  char path[90];
  snprintf(path, sizeof(path), "/zmanim?cfg=json&geo=zip&sec=1&start=%s&end=%s", start, end);
  JsonDocument filter;
  filter["times"]["sunrise"] = true;
  JsonDocument result;
  if (const char* error = fetchJson(path, zip, filter, result)) {
    return error;
  }

  const JsonObjectConst sunrises = result["times"]["sunrise"].as<JsonObjectConst>();
  for (uint8_t i = 0; i < nightCount; ++i) {
    char date[11];
    LightingNight& night = candidate.nights[i];
    time_t sunriseDate;
    if (!dateText(morningDates[i], date) ||
        !readTimestamp(sunrises[date] | "", night.sunrise, &sunriseDate) ||
        sunriseDate != morningDates[i] || night.sunrise <= night.lighting ||
        (i + 1 < nightCount && night.sunrise >= candidate.nights[i + 1].lighting)) {
      return "Hebcal did not return a valid sunrise for every night.";
    }
  }
  return nullptr;
}
}  // namespace

int scheduleYear(time_t now) {
  // After the January crossover, show the upcoming season for the current year.
  tm date = {};
  if (!gmtime_r(&now, &date) || date.tm_year < 124) {
    return 0;
  }
  return date.tm_year + 1900 - (date.tm_mon == 0 && date.tm_mday <= 10);
}

uint8_t activeNight(const LightingSchedule& schedule, time_t now) {
  for (uint8_t i = 0; i < nightCount; ++i) {
    const LightingNight& night = schedule.nights[i];
    if (now >= night.lighting && now < night.sunrise) {
      return i + 1;
    }
  }
  return 0;
}

const char* fetchSchedule(const char* zip, int year, LightingSchedule& schedule) {
  LightingSchedule candidate;
  time_t morningDates[nightCount] = {};
  if (const char* error = fetchLighting(zip, year, candidate, morningDates)) {
    return error;
  }
  if (const char* error = fetchSunrises(zip, candidate, morningDates)) {
    return error;
  }
  candidate.year = year;
  schedule = candidate;
  return nullptr;
}
