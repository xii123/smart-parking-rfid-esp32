// Perintah UART 115200 baud, akhiri dengan Enter.
#pragma once
#include "app.h"
#include "slots.h"
#include "storage.h"

namespace serial_cmd {
inline void printUid(const Uid &u) {
  for (uint8_t i = 0; i < u.len; i++) Serial.printf("%s%02X", i ? " " : "", u.bytes[i]);
}

inline void help() {
  Serial.println(
    "HELP             daftar perintah\n"
    "STATUS           keadaan sistem\n"
    "LIST             daftar kartu\n"
    "ENROLL           mulai/batal mode daftar kartu\n"
    "ADD <UID>        tambah kartu, contoh: ADD 05 3C 80 05\n"
    "DEL <UID>        hapus kartu\n"
    "CLEAR            hapus semua kartu\n"
    "SET GATE <ms>    lama palang terbuka (1000-15000)\n"
    "SET CARS <n>     koreksi jumlah mobil (0-4)\n"
    "OPEN IN          buka palang masuk (jumlah mobil tidak berubah)\n"
    "OPEN OUT         buka palang keluar\n"
    "HANG             uji watchdog: program sengaja macet lalu reset");
}

inline void status() {
  Serial.printf("Gerbang masuk : %s\n", entryStateName(app.entry.state));
  Serial.printf("Gerbang keluar: %s\n", app.exitGate.open ? "TERBUKA" : "TERTUTUP");
  Serial.printf("Mobil         : %u menurut gerbang, %u menurut sensor\n", app.cars, slots::occupiedCount());
  Serial.printf("Slot kosong   : %u\n", slots::freeNow());
  for (uint8_t i = 0; i < SLOT_COUNT; i++)
    Serial.printf("Slot %u        : %s%s\n", i + 1, slots::occupied(i) ? "TERISI" : "KOSONG",
                  SLOT_INSTALLED[i] ? "" : " (sensor belum dipasang)");
  Serial.printf("RC522         : %s\n", app.rfidOk ? "OK" : "ERROR");
  Serial.printf("Selisih hitung: %s\n", app.mismatch ? "YA" : "tidak");
  Serial.printf("Kartu         : %u dari %u\n", storage::cardCount, MAX_CARDS);
  Serial.printf("Lama palang   : %lu ms\n", (unsigned long)app.gateMs);
}

inline void list() {
  Serial.printf("%u kartu terdaftar\n", storage::cardCount);
  for (uint8_t i = 0; i < storage::cardCount; i++) {
    Serial.printf("%u. ", i + 1);
    printUid(storage::cards[i]);
    Serial.println();
  }
}

inline void addCard(const char *text) {
  Uid uid;
  if (!parseUid(text, uid)) {
    Serial.println("ERR UID harus 4, 7, atau 10 byte heksadesimal");
    return;
  }
  switch (storage::add(uid)) {
    case storage::AddResult::ADDED: Serial.println("OK kartu ditambah"); break;
    case storage::AddResult::EXISTS: Serial.println("ERR kartu sudah terdaftar"); break;
    case storage::AddResult::LIST_FULL: Serial.println("ERR daftar kartu penuh"); break;
    case storage::AddResult::SAVE_FAILED: Serial.println("ERR gagal menyimpan"); break;
  }
}

inline void deleteCard(const char *text) {
  Uid uid;
  if (!parseUid(text, uid) || storage::find(uid) < 0) Serial.println("ERR kartu tidak ditemukan");
  else Serial.println(storage::removeCard(uid) ? "OK kartu dihapus" : "ERR gagal menyimpan");
}

// Bilangan bulat tanpa tanda; menolak teks kosong dan karakter lain.
inline bool parseNumber(const char *s, uint32_t lo, uint32_t hi, uint32_t &out) {
  if (!isdigit((unsigned char)*s)) return false;
  char *end;
  unsigned long v = strtoul(s, &end, 10);
  if (*end || v < lo || v > hi) return false;
  out = v;
  return true;
}

inline void run(const char *cmd) {
  uint32_t n;
  if (!strcmp(cmd, "HELP")) {
    help();
  } else if (!strcmp(cmd, "STATUS")) {
    status();
  } else if (!strcmp(cmd, "LIST")) {
    list();
  } else if (!strcmp(cmd, "ENROLL")) {
    app.enrollRequest = true;
  } else if (!strncmp(cmd, "ADD ", 4)) {
    addCard(cmd + 4);
  } else if (!strncmp(cmd, "DEL ", 4)) {
    deleteCard(cmd + 4);
  } else if (!strcmp(cmd, "CLEAR")) {
    Serial.println(storage::clearCards() ? "OK semua kartu dihapus" : "ERR gagal menyimpan");
  } else if (!strncmp(cmd, "SET GATE ", 9)) {
    if (parseNumber(cmd + 9, GATE_MS_MIN, GATE_MS_MAX, n)) {
      app.gateMs = n;
      storage::saveGateMs();
      Serial.println("OK");
    } else {
      Serial.println("ERR nilai 1000-15000");
    }
  } else if (!strncmp(cmd, "SET CARS ", 9)) {
    if (parseNumber(cmd + 9, 0, SLOT_COUNT, n)) {
      setCars(n);
      Serial.println("OK");
    } else {
      Serial.println("ERR nilai 0-4");
    }
  } else if (!strcmp(cmd, "OPEN IN")) {
    Serial.println(openEntryManual() ? "OK" : "ERR sedang mode daftar");
  } else if (!strcmp(cmd, "OPEN OUT")) {
    openExitManual();
    Serial.println("OK");
  } else if (!strcmp(cmd, "HANG")) {
    Serial.println("Program dibuat macet, watchdog akan mereset dalam 5 detik");
    Serial.flush();
    volatile bool stuck = true;
    while (stuck) {}
  } else {
    Serial.println("ERR perintah tidak dikenal, ketik HELP");
  }
}

inline void update() {
  static char buf[64];
  static uint8_t len = 0;
  static bool overflow = false;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      while (len && buf[len - 1] == ' ') len--;
      buf[len] = 0;
      if (overflow) Serial.println("ERR perintah terlalu panjang");
      else if (len) run(buf);
      len = 0;
      overflow = false;
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = toupper((unsigned char)c);
    } else {
      overflow = true;
    }
  }
}
}  // namespace serial_cmd
