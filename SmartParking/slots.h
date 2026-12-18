// Sensor slot TCRT5000 (digital, debounce).
#pragma once
#include "app.h"

namespace slots {
inline Debouncer sensor[SLOT_COUNT];

inline bool readRaw(uint8_t i) {
  return SLOT_INSTALLED[i] && digitalRead(SLOT_PINS[i]) == SLOT_OCCUPIED_LEVEL;
}

inline void begin() {
  for (uint8_t i = 0; i < SLOT_COUNT; i++) {
    pinMode(SLOT_PINS[i], INPUT);
    sensor[i].begin(readRaw(i), millis());
  }
}

inline void update(uint32_t now) {
  for (uint8_t i = 0; i < SLOT_COUNT; i++)
    if (sensor[i].update(readRaw(i), now, SLOT_DEBOUNCE_MS))
      Serial.printf("[SLOT] %u %s\n", i + 1, sensor[i].stable ? "TERISI" : "KOSONG");
}

inline bool occupied(uint8_t i) { return sensor[i].stable; }

inline uint8_t occupiedCount() {
  uint8_t n = 0;
  for (uint8_t i = 0; i < SLOT_COUNT; i++) n += sensor[i].stable;
  return n;
}

inline uint8_t capacity() { return installedCount(SLOT_INSTALLED, SLOT_COUNT); }
inline uint8_t freeNow() { return lotFree(capacity(), app.cars, occupiedCount(), EXIT_SENSOR_INSTALLED); }
}  // namespace slots
