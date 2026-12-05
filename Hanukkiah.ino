#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP8266WebServer.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <LittleFS.h>

#include "Schedule.h"
#include "WebPage.h"
#include "wifi_secrets.h"

constexpr uint8_t ledPins[] = {D0, D1, D2, D3, D4, D5, D6, D7, 1};  // Candle 8 uses TX.
constexpr uint8_t pwmOff = 100;
constexpr uint8_t settingsVersion = 2;
constexpr char settingsPath[] = "/settings.bin";
constexpr char pendingSettingsPath[] = "/settings.tmp";
constexpr char hostname[] = "hanukkiah";
constexpr char controlHeader[] = "X-Hanukkiah-Control";
constexpr unsigned long scheduleRetryMs = 5UL * 60 * 1000;

struct Settings {
  uint8_t version = settingsVersion;
  uint8_t pwm = 80;
  char zip[6] = {};
  uint8_t startInManual = 0;
};

constexpr size_t legacySettingsSize = offsetof(Settings, startInManual);

ESP8266WebServer server(80);
Settings settings;
LightingSchedule lightingSchedule;
const char* scheduleError = nullptr;
bool storageReady = false;
bool mdnsRunning = false;
bool manualMode = false;
bool triedSchedule = false;
uint16_t ledMask = 0;
uint8_t appliedPwm = pwmOff;
unsigned long lastScheduleAttempt = 0;
unsigned long lastScheduleTick = 0;

bool allDigits(const String& input) {
  for (char digit : input) {
    if (digit < '0' || digit > '9') {
      return false;
    }
  }
  return !input.isEmpty();
}

bool validZip(const String& zip) {
  return zip.isEmpty() || (zip.length() == 5 && allDigits(zip));
}

void loadSettings() {
  storageReady = LittleFS.begin();
  if (!storageReady) {
    return;
  }
  File file = LittleFS.open(settingsPath, "r");
  if (!file) {
    return;
  }
  Settings saved;
  const size_t size = file.size();
  if ((size == legacySettingsSize || size == sizeof(saved)) &&
      file.read(reinterpret_cast<uint8_t*>(&saved), size) == size &&
      ((size == legacySettingsSize && saved.version == 1) ||
       (size == sizeof(saved) && saved.version == settingsVersion)) &&
      saved.pwm <= pwmOff && saved.zip[5] == '\0' && validZip(saved.zip) &&
      saved.startInManual <= 1) {
    saved.version = settingsVersion;
    settings = saved;
  }
}

bool saveSettings(const Settings& updated) {
  if (!storageReady) {
    return false;
  }
  File file = LittleFS.open(pendingSettingsPath, "w");
  if (!file) {
    return false;
  }
  const size_t written = file.write(reinterpret_cast<const uint8_t*>(&updated), sizeof(updated));
  file.close();
  if (written == sizeof(updated) && LittleFS.rename(pendingSettingsPath, settingsPath)) {
    return true;
  }
  LittleFS.remove(pendingSettingsPath);
  return false;
}

void setLeds(uint16_t mask) {
  if (mask == ledMask && appliedPwm == settings.pwm) {
    return;
  }
  for (uint8_t i = 0; i < sizeof(ledPins); ++i) {
    analogWrite(ledPins[i], (mask & (1U << i)) ? settings.pwm : pwmOff);
  }
  ledMask = mask;
  appliedPwm = settings.pwm;
}

void updateNormalLights(time_t now) {
  if (!manualMode) {
    const uint8_t night = activeNight(lightingSchedule, now);
    // Bit 0 is the shamash. The other bits are candles 1 through the current night.
    setLeds(night ? (1U << (night + 1)) - 1 : 0);
  }
}

const char* normalStatus(time_t now) {
  if (!settings.zip[0]) {
    return "Save a ZIP code to load the schedule.";
  }
  if (scheduleYear(now) == 0) {
    return "Waiting for the board to sync its clock with NTP.";
  }
  if (scheduleError) {
    return scheduleError;
  }
  if (!lightingSchedule.year) {
    return "Loading candle-lighting and sunrise times from Hebcal.";
  }
  if (now >= lightingSchedule.nights[nightCount - 1].sunrise) {
    return "All eight nights are complete for this season.";
  }
  return activeNight(lightingSchedule, now) ? "Candles are scheduled on until sunrise." :
                                              "Candles are scheduled off until the next lighting time.";
}

void sendState() {
  const time_t now = time(nullptr);
  JsonDocument doc;
  doc["mode"] = manualMode ? "manual" : "normal";
  doc["startupMode"] = settings.startInManual ? "manual" : "normal";
  doc["pwm"] = settings.pwm;
  doc["zip"] = settings.zip;
  doc["leds"] = ledMask;
  doc["now"] = now;
  doc["activeNight"] = activeNight(lightingSchedule, now);
  doc["status"] = normalStatus(now);
  doc["location"] = lightingSchedule.location;
  doc["timeZone"] = lightingSchedule.timeZone;
  JsonArray nights = doc["nights"].to<JsonArray>();
  if (lightingSchedule.year) {
    for (const LightingNight& night : lightingSchedule.nights) {
      JsonObject item = nights.add<JsonObject>();
      item["lighting"] = night.lighting;
      item["sunrise"] = night.sunrise;
    }
  }

  String body;
  serializeJson(doc, body);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", body);
}

bool isControlRequest() {
  if (server.header(controlHeader) == "1") {
    return true;
  }
  server.send(403, "text/plain", "Open the Hanukkiah page to use the controls.");
  return false;
}

void updateSettings() {
  if (!isControlRequest()) {
    return;
  }
  const String pwm = server.arg("pwm");
  const String zip = server.arg("zip");
  if (!server.hasArg("zip") || !validZip(zip) || pwm.length() > 3 ||
      !allDigits(pwm) || pwm.toInt() > pwmOff) {
    server.send(400, "text/plain", "Enter PWM 0 through 100 and a five-digit ZIP code or leave ZIP blank.");
    return;
  }

  Settings updated = settings;
  updated.pwm = pwm.toInt();
  zip.toCharArray(updated.zip, sizeof(updated.zip));
  if (server.hasArg("startupMode")) {
    const String startupMode = server.arg("startupMode");
    if (startupMode != "normal" && startupMode != "manual") {
      server.send(400, "text/plain", "Choose Normal or Manual startup mode.");
      return;
    }
    updated.startInManual = startupMode == "manual";
  }
  const bool changedZip = strcmp(updated.zip, settings.zip) != 0;
  if (changedZip || updated.pwm != settings.pwm || updated.startInManual != settings.startInManual) {
    if (!saveSettings(updated)) {
      server.send(500, "text/plain", "Could not save settings to flash.");
      return;
    }
    settings = updated;
  }
  if (changedZip) {
    lightingSchedule = LightingSchedule{};
    scheduleError = nullptr;
    triedSchedule = false;
  }
  if (manualMode) {
    setLeds(ledMask);
  } else {
    updateNormalLights(time(nullptr));
  }
  sendState();
}

void updateMode() {
  if (!isControlRequest()) {
    return;
  }
  const String mode = server.arg("mode");
  if (mode != "normal" && mode != "manual") {
    server.send(400, "text/plain", "Choose Normal or Manual mode.");
    return;
  }
  manualMode = mode == "manual";
  updateNormalLights(time(nullptr));
  sendState();
}

void updateLed() {
  if (!isControlRequest()) {
    return;
  }
  if (!manualMode) {
    server.send(409, "text/plain", "Switch to Manual mode to control individual LEDs.");
    return;
  }
  const String led = server.arg("led");
  const String on = server.arg("on");
  if (led.length() != 1 || led[0] < '0' || led[0] > '8' || (on != "0" && on != "1")) {
    server.send(400, "text/plain", "Choose a valid LED and on/off setting.");
    return;
  }
  const uint16_t bit = 1U << (led[0] - '0');
  setLeds(on == "1" ? ledMask | bit : ledMask & ~bit);
  sendState();
}

void updateSchedule(bool connected) {
  const unsigned long tick = millis();
  if (manualMode || tick - lastScheduleTick < 250) {
    return;
  }
  lastScheduleTick = tick;
  const time_t now = time(nullptr);
  updateNormalLights(now);
  const int year = scheduleYear(now);
  if (!settings.zip[0] || !connected || year == 0 || lightingSchedule.year == year ||
      (triedSchedule && tick - lastScheduleAttempt < scheduleRetryMs)) {
    return;
  }
  triedSchedule = true;
  scheduleError = fetchSchedule(settings.zip, year, lightingSchedule);
  lastScheduleAttempt = millis();
  updateNormalLights(time(nullptr));
}

void setup() {
  analogWriteRange(pwmOff);
  for (uint8_t pin : ledPins) {
    digitalWrite(pin, HIGH);
    pinMode(pin, OUTPUT);
  }
  loadSettings();
  manualMode = settings.startInManual;

  server.collectHeaders(controlHeader);
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, PSTR("text/html; charset=utf-8"), webPage);
  });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/settings", HTTP_POST, updateSettings);
  server.on("/api/mode", HTTP_POST, updateMode);
  server.on("/api/led", HTTP_POST, updateLed);

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.hostname(hostname);
  WiFi.setAutoReconnect(true);
  WiFi.begin(wifiSsid, wifiPassword);
  configTime(0, 0, "time.cloudflare.com", "pool.ntp.org");
  server.begin();
}

void loop() {
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected) {
    if (!mdnsRunning && MDNS.begin(hostname)) {
      MDNS.addService("http", "tcp", 80);
      mdnsRunning = true;
    }
    if (mdnsRunning) {
      MDNS.update();
    }
    server.handleClient();
  } else if (mdnsRunning) {
    MDNS.close();
    mdnsRunning = false;
  }
  updateSchedule(connected);
}
