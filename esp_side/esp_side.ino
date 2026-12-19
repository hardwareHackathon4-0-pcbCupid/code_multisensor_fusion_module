#include <Arduino.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <WiFi.h>
#include "config.h"

WebServer server(HTTP_PORT);

bool laser1State = false;
bool laser2State = false;

String wifiSsid = "";
String wifiPass = "";
String hostname = "glyph-s3-solar";
String apSsid = "GlyphS3-Setup";
String apPass = "change-me-123";

void applyLasers() {
  digitalWrite(PIN_LASER_1, laser1State ? HIGH : LOW);
  digitalWrite(PIN_LASER_2, laser2State ? HIGH : LOW);
}

bool loadWifiConfig() {
  File f = LittleFS.open("/wifi.json", "r");
  if (!f) {
    Serial.println("CFG error: cannot open /wifi.json");
    return false;
  }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err) {
    Serial.printf("CFG error: JSON parse failed (%s)\n", err.c_str());
    return false;
  }

  wifiSsid = doc["ssid"] | "";
  wifiPass = doc["password"] | "";
  hostname = doc["hostname"] | "glyph-s3-solar";
  apSsid   = doc["ap_ssid"] | "GlyphS3-Setup1";
  apPass   = doc["ap_password"] | "sensor1234";

  Serial.printf("CFG ssid='%s' pass_len=%u ap_ssid='%s'\n",
                wifiSsid.c_str(),
                static_cast<unsigned>(wifiPass.length()),
                apSsid.c_str());

  return wifiSsid.length() > 0;
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(hostname.c_str());
  WiFi.setSleep(false);  // Lower latency for polling/control

  if (wifiSsid.length() > 0) {
    WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
      delay(250);
    }
  }

  if (WiFi.status() != WL_CONNECTED) {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(apSsid.c_str(), apPass.length() >= 8 ? apPass.c_str() : nullptr);
  }
  // Inside connectWiFi(), after the timeout loop:
Serial.printf("STA status=%d IP=%s\n",
              static_cast<int>(WiFi.status()),
              WiFi.localIP().toString().c_str());
}

void handleRoot() {
  if (!LittleFS.exists("/index.html")) {
    server.send(404, "text/plain", "Missing /index.html in LittleFS");
    return;
  }
  File f = LittleFS.open("/index.html", "r");
  server.streamFile(f, "text/html");
  f.close();
}

void handleTelemetry() {
  int raw = analogRead(PIN_SOLAR_VS1);
  float volts = (raw / ADC_MAX) * ADC_VREF * SOLAR_DIVIDER_SCALE;

  char payload[160];
  snprintf(
    payload, sizeof(payload),
    "{\"raw\":%d,\"volts\":%.3f,\"l1\":%s,\"l2\":%s,\"uptime_ms\":%lu}",
    raw, volts,
    laser1State ? "true" : "false",
    laser2State ? "true" : "false",
    static_cast<unsigned long>(millis())
  );

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", payload);
}

void handleLaser() {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"error\":\"missing body\"}");
    return;
  }

  JsonDocument doc;
  if (deserializeJson(doc, server.arg("plain"))) {
    server.send(400, "application/json", "{\"error\":\"invalid json\"}");
    return;
  }

  if (doc["l1"].is<bool>()) laser1State = doc["l1"].as<bool>();
  if (doc["l2"].is<bool>()) laser2State = doc["l2"].as<bool>();
  applyLasers();

  handleTelemetry();
}

void setup() {
  Serial.begin(115200);

  pinMode(PIN_LASER_1, OUTPUT);
  pinMode(PIN_LASER_2, OUTPUT);
  applyLasers();

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_SOLAR_VS1, ADC_11db);

  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS mount failed");
  }

  loadWifiConfig();
  connectWiFi();

  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/telemetry", HTTP_GET, handleTelemetry);
  server.on("/api/laser", HTTP_POST, handleLaser);
  server.begin();

  if (!LittleFS.begin(false)) {
    Serial.println("LittleFS mount failed (check partition offset / flash data)");
  }
}

void loop() {
  server.handleClient();
}
