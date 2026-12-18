// ESP32 sebagai access point; halaman status di http://192.168.4.1 (hanya lihat).
// Tampilan ada di halaman.h; file ini hanya mengirim halaman dan data.
#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include "app.h"
#include "slots.h"
#include "leds595.h"
#include "storage.h"
#include "halaman.h"

namespace web_dashboard {
inline WebServer server(80);

inline const char *jsonBool(bool v) { return v ? "true" : "false"; }

inline void sendStatus() {
  uint32_t now = millis();
  String slotsJson, installedJson, logJson;
  for (uint8_t i = 0; i < SLOT_COUNT; i++) {
    if (i) slotsJson += ',', installedJson += ',';
    slotsJson += jsonBool(slots::occupied(i));
    installedJson += jsonBool(SLOT_INSTALLED[i]);
  }
  for (uint8_t i = 0; i < app.logCount; i++) {
    const CardLog &e = app.log[i];
    char uid[32] = "";
    for (uint8_t b = 0; b < e.uid.len; b++)
      snprintf(uid + strlen(uid), sizeof(uid) - strlen(uid), "%s%02X", b ? " " : "", e.uid.bytes[b]);
    char item[96];
    snprintf(item, sizeof(item), "%s{\"uid\":\"%s\",\"result\":\"%s\",\"age\":%lu}", i ? "," : "", uid, e.result,
             (unsigned long)((now - e.at) / 1000));
    logJson += item;
  }
  char json[512];
  snprintf(json, sizeof(json),
           "{\"entry\":\"%s\",\"message\":\"%s\",\"exitOpen\":%s,\"cars\":%u,\"occupied\":%u,\"free\":%u,"
           "\"capacity\":%u,\"ledGreen\":%s,\"ledRed\":%s,\"exitSensor\":%s,\"rfidOk\":%s,\"mismatch\":%s,"
           "\"cards\":%u,\"uptime\":%lu,\"seq\":%lu,",
           entryStateName(app.entry.state), app.message, jsonBool(app.exitGate.open), app.cars, slots::occupiedCount(),
           slots::freeNow(), slots::capacity(), jsonBool(leds595::green), jsonBool(leds595::red),
           jsonBool(EXIT_SENSOR_INSTALLED), jsonBool(app.rfidOk), jsonBool(app.mismatch), storage::cardCount,
           (unsigned long)(now / 1000), (unsigned long)app.logSeq);
  String body = json;
  body += "\"slots\":[" + slotsJson + "],\"installed\":[" + installedJson + "],\"log\":[" + logJson + "]}";
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", body);
}

inline bool begin() {
  WiFi.mode(WIFI_AP);
  bool ok = WiFi.softAP(AP_SSID, AP_PASS);
  server.on("/", HTTP_GET, [] { server.send_P(200, "text/html; charset=utf-8", PAGE); });
  server.on("/api/status", HTTP_GET, sendStatus);
  server.on("/favicon.ico", HTTP_GET, [] { server.send(204); });
  server.onNotFound([] { server.send(404, "text/plain", "Tidak ditemukan"); });
  server.begin();
  return ok;
}

inline void update() { server.handleClient(); }
}  // namespace web_dashboard
