// Semua pengaturan pin, waktu, dan kalibrasi ada di file ini.
#pragma once
#include <Arduino.h>

// ---------- Pin ----------
constexpr uint8_t PIN_SPI_SCK = 18;   // RC522 SCK + 74HC595 SH_CP
constexpr uint8_t PIN_SPI_MISO = 19;  // RC522 MISO
constexpr uint8_t PIN_SPI_MOSI = 23;  // RC522 MOSI + 74HC595 DS
constexpr uint8_t PIN_RFID_SS = 5;
constexpr uint8_t PIN_RFID_RST = 17;
constexpr uint8_t PIN_595_LATCH = 4;
constexpr uint8_t PIN_SERVO_IN = 13;
constexpr uint8_t PIN_SERVO_OUT = 25;
constexpr uint8_t PIN_BUZZER = 33;
constexpr uint8_t PIN_IR_EXIT = 22;
constexpr uint8_t PIN_BOOT = 0;
// LED status parkir langsung di pin (tanpa 74HC595): hijau = masih ada slot, merah = penuh.
constexpr uint8_t PIN_LED_GREEN = 26;
constexpr uint8_t PIN_LED_RED = 27;

// ---------- Slot (TCRT5000, pin DO) ----------
constexpr uint8_t SLOT_COUNT = 4;
// GPIO 34-39 tidak punya pull-up internal: modul harus punya pull-up sendiri di DO.
// A1 dan A2 sengaja ditukar (35 lalu 34): sensor di maket terpasang terbalik, diperbaiki di kode saja.
constexpr uint8_t SLOT_PINS[SLOT_COUNT] = {35, 34, 36, 39};
// Isi false untuk slot yang sensornya belum dipasang (pin mengambang = baca acak).
// Kapasitas parkir = jumlah slot yang true.
constexpr bool SLOT_INSTALLED[SLOT_COUNT] = {true, true, true, true};
// BELUM DIVERIFIKASI: ubah ke HIGH jika modul memberi HIGH saat ada mobil.
constexpr uint8_t SLOT_OCCUPIED_LEVEL = LOW;
constexpr uint32_t SLOT_DEBOUNCE_MS = 500;

// ---------- Gerbang ----------
// Lebar pulsa servo (mikrodetik). Sesuaikan dengan posisi palang di maket.
constexpr uint16_t SERVO_IN_CLOSED_US = 500;
constexpr uint16_t SERVO_IN_OPEN_US = 1450;
constexpr uint16_t SERVO_OUT_CLOSED_US = 500;
constexpr uint16_t SERVO_OUT_OPEN_US = 1450;
constexpr uint32_t GATE_MS_DEFAULT = 4000;
constexpr uint32_t GATE_MS_MIN = 1000;
constexpr uint32_t GATE_MS_MAX = 15000;
// Ubah ke true setelah FC-51 terpasang. Selama false, penuh/kosong hanya dari sensor slot.
constexpr bool EXIT_SENSOR_INSTALLED = true;
constexpr uint8_t EXIT_DETECT_LEVEL = LOW;  // FC-51: LOW = ada objek
constexpr uint32_t EXIT_REARM_MS = 700;     // sensor harus bersih selama ini sebelum mobil berikutnya dihitung

// ---------- Waktu lain ----------
constexpr uint32_t RFID_POLL_MS = 100;
constexpr uint32_t RFID_HEALTH_MS = 2000;
constexpr uint32_t NOTICE_MS = 2000;  // lama tampilan DITOLAK / PENUH
constexpr uint32_t ENROLL_TIMEOUT_MS = 15000;
constexpr uint32_t BUTTON_DEBOUNCE_MS = 50;
constexpr uint32_t MISMATCH_MS = 10000;
constexpr uint32_t WDT_TIMEOUT_MS = 5000;

// ---------- Kartu ----------
constexpr uint8_t MAX_CARDS = 20;
// Kartu akses bawaan, didaftarkan setiap kali ESP32 menyala (DEL/CLEAR berlaku sampai reset).
// Kartu lain ditolak sampai didaftarkan lewat BOOT atau UART.
constexpr const char* DEFAULT_CARDS[] = {"05 3C 80 05", "92 2F B7 DF", "30 6E A6 65"};

// ---------- WiFi access point ----------
constexpr char AP_SSID[] = "SmartParking";
constexpr char AP_PASS[] = "parkir1234";  // minimal 8 karakter
