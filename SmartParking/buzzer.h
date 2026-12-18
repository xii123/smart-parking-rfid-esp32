// Buzzer pasif, pola nada non-blocking. Setiap kejadian punya nada berbeda.
#pragma once
#include "config.h"

namespace buzzer {
struct Note {
  uint16_t freq;  // 0 = diam
  uint16_t ms;    // 0 = akhir pola
};
constexpr Note ENTER[] = {{1500, 100}, {2200, 150}, {0, 0}};                             // naik
constexpr Note DENIED[] = {{400, 600}, {0, 0}};                                          // rendah panjang
constexpr Note FULL[] = {{900, 120}, {0, 80}, {900, 120}, {0, 80}, {900, 120}, {0, 0}};  // tiga pendek
constexpr Note ENROLL[] = {{1800, 80}, {0, 60}, {1800, 80}, {0, 0}};                     // dua pendek tinggi
constexpr Note SAVED[] = {{1500, 80}, {2000, 80}, {2600, 200}, {0, 0}};                  // tiga naik
constexpr Note CANCEL[] = {{1500, 100}, {800, 150}, {0, 0}};                             // turun
constexpr Note LEAVE[] = {{2200, 100}, {0, 0}};                                          // satu pendek

inline const Note *current = nullptr;
inline uint32_t since = 0;

inline bool begin() { return ledcAttachChannel(PIN_BUZZER, 2000, 10, 4); }

inline void play(const Note *pattern) {
  current = pattern;
  since = millis();
  ledcWriteTone(PIN_BUZZER, current->freq);
}

// Memakai millis() sendiri: nada bisa dimulai setelah waktu awal putaran loop.
inline void update() {
  uint32_t now = millis();
  if (!current || now - since < current->ms) return;
  current++;
  since = now;
  ledcWriteTone(PIN_BUZZER, current->freq);
  if (current->ms == 0) current = nullptr;
}
}  // namespace buzzer
