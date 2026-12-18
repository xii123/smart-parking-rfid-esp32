// Uji servo saja: servo bergerak bolak-balik terus, tanpa kartu dan tanpa sensor.
// Board: ESP32 Dev Module. Serial Monitor: 115200.
// Oranye ke D13, merah ke + adaptor 5V, cokelat ke - adaptor DAN GND ESP32.
const uint8_t PIN_SERVO = 13;
const uint8_t PIN_LED_BOARD = 2;  // LED biru di board ikut berkedip

void gerak(int us, const char *nama) {
  ledcWrite(PIN_SERVO, (uint32_t)us * 65536UL / 20000UL);  // 50 Hz, 16 bit
  Serial.printf("Servo ke posisi %s (%d us)\n", nama, us);
  delay(1500);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_BOARD, OUTPUT);
  bool ok = ledcAttach(PIN_SERVO, 50, 16);
  Serial.println(ok ? "PWM di D13 aktif" : "PWM GAGAL");
}

void loop() {
  digitalWrite(PIN_LED_BOARD, LOW);
  gerak(1000, "tutup");
  digitalWrite(PIN_LED_BOARD, HIGH);
  gerak(2000, "buka");
}
