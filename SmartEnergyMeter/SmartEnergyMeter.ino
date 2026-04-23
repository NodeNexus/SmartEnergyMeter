/*
 * ESP32 smart energy meter
 * Measures RMS voltage, RMS current, real power, power factor and energy (kWh)
 * with an isolated ZMPT101B voltage module and an ACS712 current sensor.
 *
 * MAINS VOLTAGE CAN KILL. Never bring mains to the ESP32 through resistors.
 * Use the isolated voltage module, an enclosure and a fuse.
 */
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include "page.h"

const char *AP_SSID = "EnergyMeter-ESP32";
const char *AP_PASSWORD = "change-me-123";  // 8 characters or more

constexpr uint8_t CURRENT_PIN = 34;  // ACS712 OUT through a 10k/20k divider
constexpr uint8_t VOLTAGE_PIN = 35;  // ZMPT101B OUT through a 10k/20k divider

// Calibration. Compare the page with a trusted meter and scale these to match.
constexpr float DIVIDER = 20.0f / 30.0f;
constexpr float SENSOR_MV_PER_AMP = 66.0f;  // ACS712: 185 for 5 A, 100 for 20 A, 66 for 30 A
constexpr float MAINS_VOLTS_PER_MV = 0.45f;  // set with the ZMPT101B trimmer in place

constexpr float NOISE_AMPS = 0.15f;       // the ACS712 reads this much with nothing connected
constexpr uint32_t WINDOW_MS = 200;       // whole mains cycles at both 50 Hz and 60 Hz
constexpr uint32_t PERIOD_MS = 1000;
constexpr uint32_t SAVE_MS = 10UL * 60000;  // spare the flash: store the total every 10 minutes

AsyncWebServer server(80);
Preferences prefs;
float voltage = NAN, current = NAN, power = NAN, powerFactor = NAN;
double energyKwh = 0;
volatile bool resetRequested = false;

void measure() {
  uint64_t sumV = 0, sumI = 0, sumVV = 0, sumII = 0, sumVI = 0;
  uint32_t count = 0;
  const uint32_t start = millis();
  while (millis() - start < WINDOW_MS) {
    const uint32_t v = analogReadMilliVolts(VOLTAGE_PIN), i = analogReadMilliVolts(CURRENT_PIN);
    sumV += v;
    sumI += i;
    sumVV += (uint64_t)v * v;
    sumII += (uint64_t)i * i;
    sumVI += (uint64_t)v * i;
    count++;
  }
  // Both sensors idle at mid-supply, so remove the average before working out RMS and power.
  const double meanV = (double)sumV / count, meanI = (double)sumI / count;
  const double ampsPerMv = 1.0 / (SENSOR_MV_PER_AMP * DIVIDER);
  voltage = sqrt(max(0.0, (double)sumVV / count - meanV * meanV)) * MAINS_VOLTS_PER_MV;
  current = sqrt(max(0.0, (double)sumII / count - meanI * meanI)) * ampsPerMv;
  power = fabs((double)sumVI / count - meanV * meanI) * MAINS_VOLTS_PER_MV * ampsPerMv;

  if (current < NOISE_AMPS) current = power = 0;
  const float apparent = voltage * current;
  powerFactor = apparent > 1 ? min(1.0f, power / apparent) : NAN;
}

void setup() {
  Serial.begin(115200);
  prefs.begin("energy");
  energyKwh = prefs.getDouble("kwh", 0);

  WiFi.softAP(AP_SSID, AP_PASSWORD);
  Serial.printf("Join Wi-Fi \"%s\" and open http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "text/html", PAGE);
  });
  server.on("/api/state", HTTP_GET, [](AsyncWebServerRequest *request) {
    JsonDocument doc;
    doc["voltage"] = voltage;
    doc["current"] = current;
    doc["power"] = power;
    doc["powerFactor"] = powerFactor;
    doc["energy"] = energyKwh;
    String body;
    serializeJson(doc, body);
    request->send(200, "application/json", body);
  });
  server.on("/api/reset", HTTP_POST, [](AsyncWebServerRequest *request) {
    resetRequested = true;
    request->send(200, "text/plain", "Energy total reset.");
  });
  server.begin();
}

void loop() {
  static uint32_t lastMeasure = millis(), lastSave = millis();
  const uint32_t elapsed = millis() - lastMeasure;
  if (elapsed >= PERIOD_MS) {
    lastMeasure = millis();
    measure();
    energyKwh += power * (elapsed / 3600000.0) / 1000.0;
    Serial.printf("%.0f V, %.2f A, %.0f W, %.3f kWh\n", voltage, current, power, energyKwh);
  }
  if (resetRequested) {
    resetRequested = false;
    energyKwh = 0;
    prefs.putDouble("kwh", 0);
  }
  if (millis() - lastSave >= SAVE_MS) {
    lastSave = millis();
    prefs.putDouble("kwh", energyKwh);
  }
  delay(5);
}
