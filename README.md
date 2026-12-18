# Smart Parking System dengan Kontrol Akses RFID

Firmware ESP32 DevKit V1 untuk maket parkir 4 slot. Palang masuk hanya terbuka jika kartu RFID terdaftar dan masih ada slot kosong.

## Cara upload

1. Buka `SmartParking/SmartParking.ino` di Arduino IDE.
2. Board: **ESP32 Dev Module** (paket esp32 4.0.0). Port: COM7 (sesuaikan dengan komputer Anda).
3. Library: **MFRC522** (versi 1.4.12).
4. Cek `SmartParking/config.h`, terutama bagian di bawah ini, lalu Upload.
5. Buka Serial Monitor: 115200 baud, akhiran baris **Newline**.

| Pengaturan di `config.h` | Kapan diubah |
|---|---|
| `SLOT_INSTALLED` | Isi `false` untuk slot yang sensornya belum terpasang |
| `EXIT_SENSOR_INSTALLED` | Ganti ke `true` setelah FC-51 terpasang; selama `false`, penuh/kosong hanya dari sensor slot |
| `SLOT_OCCUPIED_LEVEL` | Ganti ke `HIGH` jika modul TCRT5000 memberi HIGH saat ada mobil |
| `SERVO_..._CLOSED_US` / `OPEN_US` | Sesuaikan dengan posisi palang di maket |
| `AP_SSID` / `AP_PASS` | Nama dan sandi WiFi |

## LED status parkir

Hijau di **D26**, merah di **D27**, masing-masing: pin → resistor 220 ohm → kaki panjang LED → kaki pendek → GND.

| Keadaan | Hijau | Merah |
|---|---|---|
| Masih ada slot kosong | menyala | mati |
| Semua slot terpasang terisi | mati | menyala |

Kapasitas = jumlah slot yang `true` di `SLOT_INSTALLED`. LED tidak menyala? Upload `UjiLED/UjiLED.ino` dan baca Serial Monitor. LED per slot (hijau dan merah pada tiang P1-P4) dikendalikan lewat 74HC595.

## Dashboard web

Sambungkan HP ke WiFi `SmartParking` (sandi `parkir1234`), lalu buka <http://192.168.4.1>. Halaman ini hanya menampilkan status: maket 3D (geser, cubit, gulir), jumlah slot, lampu indikator, palang, sensor, grafik keterisian sejak halaman dibuka, dan 8 tempelan kartu terakhir.

Tampilan ada di `SmartParking/halaman.h`, data dikirim oleh `SmartParking/web_dashboard.h`. Setelah mengubah tampilan, upload ulang.

## Mendaftarkan kartu

Tiga kartu terdaftar otomatis setiap ESP32 menyala (`DEFAULT_CARDS` di `config.h`): `05 3C 80 05`, `92 2F B7 DF`, dan `30 6E A6 65`. Kartu lain, misalnya `F1 AA A9 9B`, ditolak. Di maket 3D, mobil hanya masuk saat kartu diterima; mobil parkir di slot setelah sensor slot mendeteksinya.

Tekan tombol BOOT, lalu tempelkan kartu dalam 15 detik. Tekan lagi untuk batal. Alternatif lewat UART: `ENROLL` atau `ADD 05 3C 80 05`.

## Perintah UART

| Perintah | Fungsi |
|---|---|
| `HELP`, `STATUS`, `LIST` | Bantuan, keadaan sistem, daftar kartu |
| `ENROLL`, `ADD <UID>`, `DEL <UID>`, `CLEAR` | Kelola kartu |
| `SET GATE <ms>` | Lama palang terbuka, 1000-15000 |
| `SET CARS <n>` | Koreksi jumlah mobil, 0-4 |
| `OPEN IN`, `OPEN OUT` | Buka palang manual |
| `HANG` | Uji watchdog: ESP32 reset sekitar 5 detik kemudian |

## Nada buzzer

| Kejadian | Nada |
|---|---|
| Diterima | Dua nada naik |
| DITOLAK | Satu nada rendah panjang |
| PENUH | Tiga nada pendek |
| MODE DAFTAR | Dua nada pendek tinggi |
| Kartu tersimpan | Tiga nada naik |
| Batal atau gagal daftar | Dua nada turun |
| Mobil keluar | Satu nada pendek |

## Fitur mikrokontroler

| Fitur | Dipakai di |
|---|---|
| GPIO input dan debounce | `slots.h`, tombol BOOT |
| External interrupt | Sensor keluar FC-51, `SmartParking.ino` |
| PWM (LEDC) | `servo_gate.h`, `buzzer.h` |
| SPI (dua perangkat, satu bus) | `rfid.h`, `leds595.h` |
| UART | `serial_cmd.h` |
| NVS | `storage.h`: kartu, jumlah mobil, lama palang tetap ada setelah mati |
| WiFi AP dan web server | `web_dashboard.h` |
| Watchdog 5 detik | `SmartParking.ino` |
| Timer `millis()` non-blocking | Semua modul |

## Keterbatasan

- Tidak ada sensor setelah palang masuk. Mobil dihitung saat palang terbuka, walau mobilnya batal masuk. Koreksi dengan `SET CARS`.
- Palang masuk menutup berdasarkan waktu, tanpa mendeteksi mobil di bawahnya.
- Dengan `EXIT_SENSOR_INSTALLED = true`: jika hitungan gerbang dan sensor berbeda lebih dari 10 detik, web menampilkan peringatan. Slot kosong dihitung dari nilai yang lebih besar.

## Uji logika di laptop

```
g++ -std=c++17 -Wall -Wextra test/test_logic.cpp -o test_logic
./test_logic
```

## Dokumentasi proyek

| Item | Keterangan |
|---|---|
| Platform | ESP32 DevKit V1, board "ESP32 Dev Module" (paket esp32 4.0.0), Arduino IDE 2.3.11 |
| Dependensi | Pustaka MFRC522 1.4.12. Pustaka lain (SPI, WiFi, WebServer, Preferences) sudah termasuk di paket esp32 |
| Skematik | `dokumentasi/skema_sinyal.png` (RFID dan sensor), `dokumentasi/skema_aktuator.png` (servo, buzzer, LED, catu daya), `dokumentasi/skema_595.png` (74HC595 dan LED per slot) |
| Diagram | `dokumentasi/diagram_blok.png`, `diagram_alur.png` (gerbang masuk), `alur_keluar.png`, `alur_utama.png` |
| Bukti pengujian | `dokumentasi/uji/` (tangkapan Serial Monitor, dashboard HP, foto LED) |
| Foto perangkat | `dokumentasi/foto_maket_1.jpg` sampai `foto_maket_4.jpg` |
| Model maket 3D | `maket/` |
| Laporan | `laporan/Laporan_Smart_Parking_RFID.pdf` |

Struktur folder: `SmartParking/` firmware utama, `test/` uji logika, `UjiLED/`, `UjiServo/`, `UjiSederhana/` sketsa uji komponen, `dokumentasi/` gambar, `laporan/` laporan.
