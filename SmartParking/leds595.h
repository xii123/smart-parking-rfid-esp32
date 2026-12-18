// Dua LED status di pin langsung, plus LED per slot lewat 74HC595 (bila dipasang).
// 74HC595: Q0-Q3 hijau, Q4-Q7 merah, aktif HIGH.
// Berbagi SCK/MOSI dengan RC522: data RC522 ikut tergeser masuk register 595,
// tetapi output baru berubah saat ST_CP naik, jadi LED tidak terganggu.
#pragma once
#include <SPI.h>
#include "slots.h"

namespace leds595 {
inline bool green = false;  // keadaan LED status terakhir yang ditulis ke pin
inline bool red = false;

inline void write(uint8_t pattern) {
  SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
  digitalWrite(PIN_595_LATCH, LOW);
  SPI.transfer(pattern);
  digitalWrite(PIN_595_LATCH, HIGH);
  SPI.endTransaction();
}

inline void begin() {
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_595_LATCH, OUTPUT);
  write(0);
}

// Ditulis ulang berkala agar pulih sendiri jika 595 terganggu derau servo.
inline void update(uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 100) return;
  last = now;
  green = slots::freeNow() > 0;
  red = !green;
  digitalWrite(PIN_LED_GREEN, green);
  digitalWrite(PIN_LED_RED, red);
  uint8_t pattern = 0;
  for (uint8_t i = 0; i < SLOT_COUNT; i++)
    if (SLOT_INSTALLED[i]) pattern |= 1 << (slots::occupied(i) ? i + 4 : i);
  write(pattern);
}
}  // namespace leds595
