// Dua servo SG90 dengan PWM LEDC 50 Hz.
#pragma once
#include "app.h"

namespace servo_gate {
constexpr uint32_t FREQ = 50;
constexpr uint8_t BITS = 16;

inline void writeUs(uint8_t pin, uint16_t us) {
  ledcWrite(pin, (uint32_t)us * (1UL << BITS) / (1000000UL / FREQ));
}
inline void setIn(bool open) { writeUs(PIN_SERVO_IN, open ? SERVO_IN_OPEN_US : SERVO_IN_CLOSED_US); }
inline void setOut(bool open) { writeUs(PIN_SERVO_OUT, open ? SERVO_OUT_OPEN_US : SERVO_OUT_CLOSED_US); }

// Safe state: kedua palang tertutup begitu PWM aktif.
inline bool begin() {
  bool okIn = ledcAttachChannel(PIN_SERVO_IN, FREQ, BITS, 0);
  bool okOut = ledcAttachChannel(PIN_SERVO_OUT, FREQ, BITS, 1);
  setIn(false);
  setOut(false);
  return okIn && okOut;
}
}  // namespace servo_gate
