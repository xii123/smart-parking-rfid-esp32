// Penyimpanan permanen (NVS): daftar kartu, jumlah mobil, lama buka palang.
#pragma once
#include <Preferences.h>
#include "app.h"

namespace storage {
inline Preferences prefs;
inline Uid cards[MAX_CARDS];
inline uint8_t cardCount = 0;

inline bool saveCards() {
  if (cardCount == 0) return !prefs.isKey("cards") || prefs.remove("cards");
  size_t size = cardCount * sizeof(Uid);
  return prefs.putBytes("cards", cards, size) == size;
}

inline bool begin() {
  if (!prefs.begin("parkir", false)) return false;
  if (prefs.isKey("cards")) {
    size_t size = prefs.getBytesLength("cards");
    if (size <= sizeof(cards) && size % sizeof(Uid) == 0) {
      prefs.getBytes("cards", cards, size);
      cardCount = size / sizeof(Uid);
    }
  }
  app.cars = min<uint8_t>(prefs.getUChar("cars", 0), SLOT_COUNT);
  app.gateMs = constrain((uint32_t)prefs.getULong("gateMs", GATE_MS_DEFAULT), GATE_MS_MIN, GATE_MS_MAX);
  return true;
}

inline int find(const Uid &u) {
  for (uint8_t i = 0; i < cardCount; i++)
    if (cards[i] == u) return i;
  return -1;
}

enum class AddResult { ADDED, EXISTS, LIST_FULL, SAVE_FAILED };

inline AddResult add(const Uid &u) {
  if (find(u) >= 0) return AddResult::EXISTS;
  if (cardCount >= MAX_CARDS) return AddResult::LIST_FULL;
  cards[cardCount++] = u;
  if (saveCards()) return AddResult::ADDED;
  cardCount--;
  return AddResult::SAVE_FAILED;
}

inline bool removeCard(const Uid &u) {
  int i = find(u);
  if (i < 0) return false;
  cards[i] = cards[--cardCount];
  return saveCards();
}

inline bool clearCards() {
  cardCount = 0;
  return saveCards();
}

inline void saveCars() { prefs.putUChar("cars", app.cars); }
inline void saveGateMs() { prefs.putULong("gateMs", app.gateMs); }
}  // namespace storage
