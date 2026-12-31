#include "net.h"

#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>

#include "battery_adc.h"
#include "config.h"
#include "motion.h"
#include "secrets.h"

#ifndef STATUS_SECRET  // an old secrets.h without this line
#define STATUS_SECRET ""
#endif

// Root certificate bundle built into the core.
extern const uint8_t CA_BUNDLE[] asm("_binary_x509_crt_bundle_start");

static void (*showOta)(int percent);
static bool servicesStarted = false;
static uint32_t lastAttempt = 0;

static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
// Shared data, access only under lock.
static Weather weather = {};
static uint32_t weatherMs = 0;
static ClaudeStatus claude;

static WebServer server(80);

// "2026-12-30T07:58" -> minutes since midnight
static int minuteOfDay(const char *iso, int fallback) {
  int hour, minute;
  if (!iso || sscanf(iso, "%*[^T]T%d:%d", &hour, &minute) != 2) return fallback;
  return hour * 60 + minute;
}

static bool fetchWeather(Weather &result) {
  char url[300];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f"
           "&current=temperature_2m,weather_code&daily=temperature_2m_max,temperature_2m_min,sunrise,sunset"
           "&timezone=auto&forecast_days=1",
           WEATHER_LATITUDE, WEATHER_LONGITUDE);

  WiFiClientSecure client;
  client.setCACertBundle(CA_BUNDLE);
  client.setHandshakeTimeout(HTTP_TIMEOUT_MS / 1000);
  HTTPClient http;
  http.setConnectTimeout(HTTP_TIMEOUT_MS);
  http.setTimeout(HTTP_TIMEOUT_MS);
  if (!http.begin(client, url)) return false;
  int status = http.GET();
  if (status != HTTP_CODE_OK) {
    Serial.printf("Weather: error %d\n", status);
    http.end();
    return false;
  }
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, http.getString());
  http.end();
  JsonVariant now = doc["current"]["temperature_2m"];
  if (error || !now.is<float>()) {
    Serial.println("Weather: unexpected reply");
    return false;
  }
  result.valid = true;
  result.temperature = now;
  result.code = doc["current"]["weather_code"];
  result.low = doc["daily"]["temperature_2m_min"][0];
  result.high = doc["daily"]["temperature_2m_max"][0];
  result.sunrise = minuteOfDay(doc["daily"]["sunrise"][0], DEFAULT_SUNRISE_MIN);
  result.sunset = minuteOfDay(doc["daily"]["sunset"][0], DEFAULT_SUNSET_MIN);
  return true;
}

// Requests run here so they do not stop the animation.
static void netTask(void *) {
  uint32_t waitMs = 0, last = 0;
  for (;;) {
    delay(500);
    if (!netConnected() || millis() - last < waitMs) continue;
    Weather fresh;
    bool ok = fetchWeather(fresh);
    last = millis();
    waitMs = ok ? WEATHER_PERIOD_MS : WEATHER_RETRY_MS;
    if (!ok) continue;
    portENTER_CRITICAL(&lock);
    weather = fresh;
    weatherMs = last;
    portEXIT_CRITICAL(&lock);
    Serial.printf("Weather: %.1f °C, code %d, free %u KB\n", fresh.temperature, fresh.code,
                  (unsigned)(ESP.getFreeHeap() / 1024));
  }
}

// POST /api/status, header X-DeskBuddy-Key, body {"session":"...","state":"working"}
static void handleStatus() {
  if (server.header("X-DeskBuddy-Key") != STATUS_SECRET) {
    server.send(401);
    return;
  }
  JsonDocument doc;
  ClaudeState state;
  if (deserializeJson(doc, server.arg("plain")) || !parseClaudeState(doc["state"] | "", state)) {
    server.send(400, "text/plain", "state: idle, working, waiting, done, error");
    return;
  }
  portENTER_CRITICAL(&lock);
  claude.report(doc["session"] | "", state, millis());
  portEXIT_CRITICAL(&lock);
  server.send(204);
  Serial.printf("Claude Code: %s\n", doc["state"].as<const char *>());
}

// GET /api/state with the same key: diagnostics when USB is closed inside the case.
static void handleState() {
  if (server.header("X-DeskBuddy-Key") != STATUS_SECRET) {
    server.send(401);
    return;
  }
  MotionState m = motionState();
  char json[384];
  snprintf(json, sizeof(json),
           "{\"sensorOk\":%d,\"sensor\":[%.2f,%.2f,%.2f],\"screen\":[%.2f,%.2f,%.2f],\"pose\":%d,"
           "\"buttonA\":%d,\"buttonB\":%d,\"batteryMv\":%u,\"uptimeS\":%u,\"resetReason\":%d,\"wakeCause\":%d,\"repairs\":%d,\"freeKb\":%u}",
           m.sensorOk, m.sensor.x, m.sensor.y, m.sensor.z, m.screen.x, m.screen.y, m.screen.z, m.pose,
           digitalRead(PIN_BUTTON_A) == LOW, digitalRead(PIN_BUTTON_B) == LOW, (unsigned)readBatteryMv(),
           (unsigned)(millis() / 1000), esp_reset_reason(), esp_sleep_get_wakeup_cause(), m.repairs, (unsigned)(ESP.getFreeHeap() / 1024));
  server.send(200, "application/json", json);
}

// A separate task so a slow client does not stop the animation.
static void webTask(void *) {
  static const char *headers[] = {"X-DeskBuddy-Key"};
  server.collectHeaders(headers, 1);
  server.on("/api/status", HTTP_POST, handleStatus);
  server.on("/api/state", HTTP_GET, handleState);
  server.begin();
  for (;;) {
    server.handleClient();
    delay(5);
  }
}

static void startWeb() {
  if (strlen(STATUS_SECRET) == 0) {
    Serial.println("Status endpoint is off: STATUS_SECRET in secrets.h is empty");
    return;
  }
  xTaskCreate(webTask, "web", 6144, nullptr, 1, nullptr);
  Serial.printf("Accepting status: http://%s.local/api/status\n", HOSTNAME);
}

static void startOta() {
  if (strlen(OTA_PASSWORD) == 0) {
    Serial.println("OTA is off: the password in secrets.h is empty");
    return;
  }
  ArduinoOTA.setMdnsEnabled(false);  // the name is already announced in netLoop()
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() {
    Serial.println("OTA: update started");
    motionStop();
    showOta(0);
  });
  ArduinoOTA.onProgress([](unsigned done, unsigned total) {
    static int shown = -1;
    int percent = done * 100ULL / total;
    if (percent != shown) showOta(percent);
    shown = percent;
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("OTA: error %u\n", error);
    if (error == OTA_AUTH_ERROR) return;  // a wrong password must not restart the robot
    delay(100);
    ESP.restart();  // sensor polling is already stopped, a restart is simpler
  });
  ArduinoOTA.begin();
  Serial.printf("OTA ready: %s.local\n", HOSTNAME);
}

void netBegin(void (*onOta)(int percent)) {
  showOta = onOta;
  if (strlen(WIFI_SSID) == 0) {
    Serial.println("Wi-Fi is off: the network name in secrets.h is empty");
    return;
  }
  WiFi.persistent(false);  // do not also store the password in NVS
  WiFi.setHostname(HOSTNAME);
  WiFi.onEvent([](WiFiEvent_t) { WiFi.setTxPower((wifi_power_t)WIFI_TX_POWER_QUARTER_DBM); },
               ARDUINO_EVENT_WIFI_STA_START);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastAttempt = millis();
  xTaskCreate(netTask, "net", 10240, nullptr, 1, nullptr);
}

void netLoop() {
  if (strlen(WIFI_SSID) == 0) return;
  static bool wasConnected = false;
  bool connected = netConnected();
  if (connected != wasConnected) {
    wasConnected = connected;
    if (connected) {
      Serial.printf("Wi-Fi: %s, signal %d dBm, power %.1f dBm\n",
                    WiFi.localIP().toString().c_str(), WiFi.RSSI(), WiFi.getTxPower() / 4.0f);
    } else {
      Serial.println("Wi-Fi: connection lost");
    }
  }
  if (connected && !servicesStarted) {
    servicesStarted = true;
    configTzTime(TIME_ZONE, NTP_SERVER_1, NTP_SERVER_2);
    MDNS.begin(HOSTNAME);
    startOta();
    startWeb();
  }
  if (!connected && millis() - lastAttempt >= WIFI_RETRY_MS) {
    lastAttempt = millis();
    Serial.printf("Wi-Fi: connecting, status %d\n", WiFi.status());
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
  if (servicesStarted && strlen(OTA_PASSWORD) > 0) ArduinoOTA.handle();
}

bool netConnected() { return WiFi.status() == WL_CONNECTED; }

bool timeIsValid() { return time(nullptr) > 1700000000; }  // before NTP the clock counts from 1970

Weather netWeather() {
  portENTER_CRITICAL(&lock);
  Weather copy = weather;
  uint32_t age = millis() - weatherMs;
  portEXIT_CRITICAL(&lock);
  if (age > WEATHER_STALE_MS) copy.valid = false;
  return copy;
}

ClaudeState netClaudeState() {
  portENTER_CRITICAL(&lock);
  ClaudeState state = claude.current(millis());
  portEXIT_CRITICAL(&lock);
  return state;
}
