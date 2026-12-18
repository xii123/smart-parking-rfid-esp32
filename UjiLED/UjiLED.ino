// Diagnosa LED: apakah masalahnya di rangkaian atau di program?
// Board: ESP32 Dev Module. Serial Monitor: 115200.
// LED hijau di D26, LED merah di D27, masing-masing lewat resistor ke GND.
#include <driver/gpio.h>

const uint8_t PIN_HIJAU = 26, PIN_MERAH = 27;
const uint8_t PIN_PEMBANDING = 32;  // sengaja kosong, harus terbaca "tidak tersambung"
const uint8_t PIN_LED_BOARD = 2;    // LED biru di board

// Pin ditarik pelan ke 3,3 V oleh resistor di dalam ESP32 (kira-kira 45 k),
// lalu tegangannya diukur. LED yang benar menahan tegangan di tengah-tengah.
uint32_t ukur(uint8_t pin) {
  pinMode(pin, INPUT);
  analogRead(pin);  // menyiapkan ADC (ini melepas pull-up, jadi pasang sesudahnya)
  gpio_pullup_en((gpio_num_t)pin);
  delay(50);
  uint32_t total = 0;
  for (int i = 0; i < 16; i++) total += analogReadMilliVolts(pin);
  gpio_pullup_dis((gpio_num_t)pin);
  return total / 16;
}

const char *arti(uint32_t mv) {
  if (mv > 2800) return "TIDAK ADA JALUR ke GND (kabel putus, salah lubang, atau LED terbalik/rusak)";
  if (mv < 500) return "TERHUBUNG LANGSUNG ke GND (korslet, atau resistor ke GND tanpa LED)";
  return "LED terpasang, arahnya benar";
}

void periksa(const char *nama, uint8_t pin) {
  uint32_t mv = ukur(pin);
  Serial.printf("  %-20s %4u mV  %s\n", nama, (unsigned)mv, arti(mv));
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_BOARD, OUTPUT);
}

void loop() {
  Serial.println("=== UJI LED ===");
  periksa("LED hijau (D26)", PIN_HIJAU);
  periksa("LED merah (D27)", PIN_MERAH);
  periksa("Pembanding (D32)", PIN_PEMBANDING);

  pinMode(PIN_HIJAU, OUTPUT);
  pinMode(PIN_MERAH, OUTPUT);
  for (int i = 0; i < 6; i++) {  // bergantian: hijau, lalu merah
    bool hijau = i % 2 == 0;
    digitalWrite(PIN_HIJAU, hijau);
    digitalWrite(PIN_MERAH, !hijau);
    digitalWrite(PIN_LED_BOARD, hijau);
    Serial.println(hijau ? "  menyalakan HIJAU" : "  menyalakan MERAH");
    delay(700);
  }
}
