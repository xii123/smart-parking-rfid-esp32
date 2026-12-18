// Pembaca RC522 (SPI).
#pragma once
#include <SPI.h>
#include <MFRC522.h>
#include "app.h"

namespace rfid {
// RST sengaja tidak diserahkan ke library: PCD_Init() membiarkan pin RST sebagai
// INPUT (mengambang) bila terbaca HIGH. Di sini RST selalu digerakkan tegas.
inline MFRC522 reader(PIN_RFID_SS, MFRC522::UNUSED_PIN);

inline void reset() {
  digitalWrite(PIN_RFID_RST, LOW);
  delay(1);
  digitalWrite(PIN_RFID_RST, HIGH);
  delay(50);
  reader.PCD_Init();
}

// Sehat = chip menjawab dan kedua driver antena menyala (TxControlReg bit 0-1).
inline bool healthy() {
  uint8_t version = reader.PCD_ReadRegister(MFRC522::VersionReg);
  uint8_t tx = reader.PCD_ReadRegister(MFRC522::TxControlReg);
  return version != 0x00 && version != 0xFF && (tx & 0x03) == 0x03;
}

inline void begin() {
  pinMode(PIN_RFID_SS, OUTPUT);
  digitalWrite(PIN_RFID_SS, HIGH);
  pinMode(PIN_RFID_RST, OUTPUT);
  reset();
  app.rfidOk = healthy();
  Serial.printf("[RFID] versi 0x%02X, TxControl 0x%02X: %s\n", reader.PCD_ReadRegister(MFRC522::VersionReg),
                reader.PCD_ReadRegister(MFRC522::TxControlReg), app.rfidOk ? "OK" : "ERROR");
}

inline void checkHealth(uint32_t now) {
  static uint32_t last = 0;
  if (now - last < RFID_HEALTH_MS) return;
  last = now;
  bool ok = healthy();
  if (!ok) {
    reset();
    ok = healthy();
  }
  if (ok != app.rfidOk) {
    app.rfidOk = ok;
    Serial.println(ok ? "[RFID] pulih" : "[RFID] ERROR: tidak merespons, cek kabel");
  }
}

// true satu kali per tempelan kartu (kartu di-halt sampai diangkat).
inline bool poll(uint32_t now, Uid &out) {
  static uint32_t last = 0;
  if (!app.rfidOk || now - last < RFID_POLL_MS) return false;
  last = now;
  if (!reader.PICC_IsNewCardPresent() || !reader.PICC_ReadCardSerial()) return false;
  out = Uid();
  out.len = min<uint8_t>(reader.uid.size, sizeof(out.bytes));
  memcpy(out.bytes, reader.uid.uidByte, out.len);
  reader.PICC_HaltA();
  return true;
}
}  // namespace rfid
