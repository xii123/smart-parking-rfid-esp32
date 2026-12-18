// Keadaan bersama yang dibaca semua modul.
#pragma once
#include "config.h"
#include "logic.h"

// Riwayat tempelan kartu untuk dashboard, indeks 0 = terbaru.
constexpr uint8_t LOG_SIZE = 8;
struct CardLog {
  Uid uid;
  const char *result = "";
  uint32_t at = 0;
};

struct App {
  CardLog log[LOG_SIZE];
  uint8_t logCount = 0;
  uint32_t logSeq = 0;  // bertambah setiap ada catatan kartu baru
  EntryFsm entry;
  ExitGate exitGate;
  uint8_t cars = 0;  // hitungan gerbang
  uint32_t gateMs = GATE_MS_DEFAULT;
  bool rfidOk = false;
  bool mismatch = false;
  bool enrollRequest = false;  // diminta lewat tombol BOOT atau UART
  const char *message = "Sistem siap";
};
extern App app;

void setMessage(const char *msg);
void setCars(uint8_t n);
bool openEntryManual();
void openExitManual();
