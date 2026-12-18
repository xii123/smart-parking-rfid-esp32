// Smart Parking System dengan Kontrol Akses RFID
// Board: ESP32 Dev Module. Library: MFRC522. Pin dan kalibrasi: config.h
#include <esp_task_wdt.h>
#include "config.h"
#include "logic.h"
#include "app.h"
#include "storage.h"
#include "slots.h"
#include "leds595.h"
#include "servo_gate.h"
#include "buzzer.h"
#include "rfid.h"
#include "serial_cmd.h"
#include "web_dashboard.h"

App app;

// ---------- Interrupt gerbang keluar ----------
volatile bool exitEdge = false;
void IRAM_ATTR onExitSensor() { exitEdge = true; }

bool exitBlocked() { return digitalRead(PIN_IR_EXIT) == EXIT_DETECT_LEVEL; }

// ---------- Aksi bersama ----------
void setMessage(const char *msg) {
  app.message = msg;
  Serial.printf("[INFO] %s\n", msg);
}

void setCars(uint8_t n) {
  if (n == app.cars) return;
  app.cars = n;
  storage::saveCars();
}

bool openEntryManual() {
  if (!app.entry.manualOpen(millis())) return false;
  servo_gate::setIn(true);
  setMessage("Palang masuk dibuka operator");
  return true;
}

void openExitManual() {
  app.exitGate.manualOpen(millis());
  servo_gate::setOut(true);
  setMessage("Palang keluar dibuka operator");
}

// ---------- Tombol BOOT ----------
void updateButton(uint32_t now) {
  static Debouncer button;
  if (button.update(digitalRead(PIN_BOOT) == LOW, now, BUTTON_DEBOUNCE_MS) && button.stable) app.enrollRequest = true;
}

// ---------- Gerbang masuk ----------
void logCard(const Uid &uid, const char *result) {
  for (uint8_t i = LOG_SIZE - 1; i > 0; i--) app.log[i] = app.log[i - 1];
  app.log[0] = {uid, result, millis()};
  if (app.logCount < LOG_SIZE) app.logCount++;
  app.logSeq++;
}

void enrollCard(const Uid &uid) {
  switch (storage::add(uid)) {
    case storage::AddResult::ADDED:
      buzzer::play(buzzer::SAVED);
      setMessage("Kartu berhasil didaftarkan");
      return;
    case storage::AddResult::EXISTS: setMessage("Kartu sudah terdaftar"); break;
    case storage::AddResult::LIST_FULL: setMessage("Daftar kartu penuh"); break;
    case storage::AddResult::SAVE_FAILED: setMessage("Gagal menyimpan kartu"); break;
  }
  buzzer::play(buzzer::CANCEL);
}

void updateEntry(uint32_t now) {
  static Uid uid;
  EntryInput in;
  in.now = now;
  in.card = rfid::poll(now, uid);
  if (in.card) {
    Serial.print("[RFID] ");
    serial_cmd::printUid(uid);
    Serial.println();
    in.registered = storage::find(uid) >= 0;
  }
  in.free = slots::freeNow();
  in.enrollToggle = app.enrollRequest;
  app.enrollRequest = false;

  switch (app.entry.update(in, app.gateMs, NOTICE_MS, ENROLL_TIMEOUT_MS)) {
    case EntryEvent::OPENED:
      servo_gate::setIn(true);
      setCars(app.cars + 1);
      buzzer::play(buzzer::ENTER);
      setMessage("Kartu diterima, silakan masuk");
      logCard(uid, "DITERIMA");
      break;
    case EntryEvent::CLOSED:
      servo_gate::setIn(false);
      setMessage("Tempelkan kartu");
      break;
    case EntryEvent::DENIED:
      buzzer::play(buzzer::DENIED);
      setMessage("Kartu tidak terdaftar");
      logCard(uid, "DITOLAK");
      break;
    case EntryEvent::FULL:
      buzzer::play(buzzer::FULL);
      setMessage("Parkir penuh, palang tetap tertutup");
      logCard(uid, "PENUH");
      break;
    case EntryEvent::READY: setMessage("Tempelkan kartu"); break;
    case EntryEvent::ENROLL_START:
      buzzer::play(buzzer::ENROLL);
      setMessage("Tempelkan kartu baru untuk didaftarkan");
      break;
    case EntryEvent::ENROLL_CARD:
      enrollCard(uid);
      logCard(uid, "DAFTAR");
      break;
    case EntryEvent::ENROLL_END:
      buzzer::play(buzzer::CANCEL);
      setMessage("Mode daftar selesai tanpa kartu");
      break;
    case EntryEvent::NONE: break;
  }
}

// ---------- Gerbang keluar ----------
void updateExit(uint32_t now) {
  bool edge = exitEdge;
  if (edge) exitEdge = false;
  switch (app.exitGate.update(edge, exitBlocked(), now, app.gateMs, EXIT_REARM_MS)) {
    case ExitEvent::CAR:
      servo_gate::setOut(true);
      buzzer::play(buzzer::LEAVE);
      if (app.cars > 0) {
        setCars(app.cars - 1);
        setMessage("Mobil keluar");
      } else {
        setMessage("Mobil keluar, tetapi hitungan sudah 0");
      }
      break;
    case ExitEvent::CLOSED:
      servo_gate::setOut(false);
      Serial.println("[INFO] Palang keluar tertutup");
      break;
    case ExitEvent::NONE: break;
  }
}

void updateMismatch(uint32_t now) {
  static MismatchMonitor monitor;
  bool m = monitor.update(app.cars, slots::occupiedCount(), now, MISMATCH_MS);
  if (m && EXIT_SENSOR_INSTALLED && !app.mismatch)
    Serial.printf("[PERINGATAN] hitungan gerbang %u, sensor %u\n", app.cars, slots::occupiedCount());
  app.mismatch = m && EXIT_SENSOR_INSTALLED;
}

void setup() {
  bool servoOk = servo_gate::begin();  // palang tertutup dulu sebelum yang lain
  Serial.begin(115200);
  Serial.println("\n=== Smart Parking ===");
  esp_reset_reason_t reason = esp_reset_reason();
  if (reason == ESP_RST_TASK_WDT || reason == ESP_RST_INT_WDT || reason == ESP_RST_WDT)
    Serial.println("[PERINGATAN] Sistem pulih dari reset watchdog");
  if (reason == ESP_RST_BROWNOUT) Serial.println("[PERINGATAN] Reset karena tegangan turun, cek catu daya servo");
  if (!servoOk) Serial.println("[ERROR] PWM servo gagal");

  pinMode(PIN_BOOT, INPUT_PULLUP);
  pinMode(PIN_IR_EXIT, INPUT_PULLUP);
  if (!storage::begin()) Serial.println("[ERROR] NVS gagal, kartu tidak bisa disimpan");
  Uid card;
  for (const char* s : DEFAULT_CARDS)
    if (parseUid(s, card) && storage::add(card) == storage::AddResult::SAVE_FAILED)
      Serial.println("[ERROR] Kartu bawaan gagal disimpan");
  if (!buzzer::begin()) Serial.println("[ERROR] PWM buzzer gagal");
  slots::begin();

  pinMode(PIN_RFID_SS, OUTPUT);  // RC522 tidak dipilih saat 595 ditulis
  digitalWrite(PIN_RFID_SS, HIGH);
  SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI);
  leds595::begin();
  rfid::begin();

  if (web_dashboard::begin())
    Serial.printf("[WEB] WiFi \"%s\", buka http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
  else
    Serial.println("[ERROR] Access point gagal");

  attachInterrupt(digitalPinToInterrupt(PIN_IR_EXIT), onExitSensor, EXIT_DETECT_LEVEL == LOW ? FALLING : RISING);
  if (exitBlocked()) exitEdge = true;  // mobil sudah menunggu di gerbang keluar saat sistem menyala

  esp_task_wdt_config_t wdt = {};
  wdt.timeout_ms = WDT_TIMEOUT_MS;
  wdt.idle_core_mask = 1 << 0;
  wdt.trigger_panic = true;
  if (esp_task_wdt_reconfigure(&wdt) != ESP_OK) Serial.println("[ERROR] Watchdog gagal diatur");
  enableLoopWDT();  // loop() harus terus berputar, kalau tidak ESP32 direset

  setMessage("Tempelkan kartu");
  Serial.println("Ketik HELP untuk daftar perintah");
}

// Penjadwal kooperatif: setiap tugas memeriksa waktunya sendiri, tanpa delay().
void loop() {
  uint32_t now = millis();
  slots::update(now);
  updateButton(now);
  rfid::checkHealth(now);
  updateEntry(now);
  updateExit(now);
  updateMismatch(now);
  leds595::update(now);
  buzzer::update();
  serial_cmd::update();
  web_dashboard::update();
}
