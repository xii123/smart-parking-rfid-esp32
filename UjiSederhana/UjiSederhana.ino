// Uji sederhana: RFID + 1 slot parkir + 1 palang servo + 2 LED (tanpa 74HC595).
// Board: ESP32 Dev Module. Serial Monitor: 115200.
#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <WebServer.h>

// Halaman dashboard yang dikirim ESP32 ke HP.

const char HALAMAN[] = R"HTML(<!DOCTYPE html>
<html lang="id"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Smart Parking</title>
<style>
*{box-sizing:border-box}
body{margin:0;padding:20px 16px;background:#14181d;color:#eef1f4;font:16px/1.4 system-ui,sans-serif}
main{max-width:480px;margin:auto}
h1{font-size:1.1rem;font-weight:600;margin:0 0 16px}
.box{border-radius:12px;padding:20px;margin-bottom:12px;background:#2a323b}
.box small{display:block;opacity:.8}
.box b{display:block;font-size:1.9rem;line-height:1.2}
.ok{background:#14713d}.bad{background:#a82828}.full{background:#8f5200}
#slot{text-align:center;padding:36px 20px}
ul{list-style:none;padding:0;margin:8px 0}
li{display:flex;justify-content:space-between;gap:12px;padding:10px 0;border-bottom:1px solid #2a323b}
li span:last-child{color:#b3bdc7;white-space:nowrap}
h2{font-size:.95rem;margin:24px 0 0;color:#b3bdc7;font-weight:600}
.warn{background:#8f5200;border-radius:10px;padding:12px}
[hidden]{display:none}
</style></head><body><main>
<h1>Smart Parking</h1>
<p class="warn" id="off" hidden>Koneksi ke ESP32 terputus.</p>
<p class="warn" id="rfid" hidden>Pembaca kartu RC522 tidak terbaca, cek kabel.</p>
<div class="box" id="slot"><small>Slot 1</small><b>...</b></div>
<div class="box" id="gate"><small>Palang</small><b>...</b></div>
<div class="box" id="card"><small>Kartu terakhir</small><b>-</b><span></span></div>
<h2>Riwayat</h2><ul id="log"></ul>
</main><script>
const $=i=>document.getElementById(i);
const W={DITERIMA:"ok",DITOLAK:"bad",PENUH:"full"};
const lama=s=>s<60?s+" dtk lalu":Math.floor(s/60)+" mnt lalu";
async function tick(){
  const a=new AbortController(),t=setTimeout(()=>a.abort(),3000);
  try{
    const d=await(await fetch("/api",{signal:a.signal})).json();
    $("slot").className="box "+(d.terisi?"bad":"ok");
    $("slot").children[1].textContent=d.terisi?"TERISI":"KOSONG";
    $("gate").className="box "+(d.terbuka?"ok":"");
    $("gate").children[1].textContent=d.terbuka?"TERBUKA":"TERTUTUP";
    const k=d.log[0];
    $("card").className="box "+(k?W[k.hasil]:"");
    $("card").children[1].textContent=k?k.hasil:"Belum ada";
    $("card").children[2].textContent=k?k.uid:"";
    $("log").innerHTML=d.log.map(x=>"<li><span>"+x.hasil+"<br>"+x.uid+"</span><span>"+lama(x.detik)+"</span></li>").join("");
    $("rfid").hidden=d.rfid;$("off").hidden=true;
  }catch(e){$("off").hidden=false}
  clearTimeout(t);setTimeout(tick,500);
}
tick();
</script></body></html>)HTML";

const uint8_t PIN_SS = 5, PIN_RST = 17;  // RC522 (SCK 18, MISO 19, MOSI 23)
const uint8_t PIN_TCRT = 34;
const uint8_t PIN_SERVO = 13;
const uint8_t PIN_HIJAU = 26, PIN_MERAH = 27;

const int LEVEL_TERISI = LOW;  // ganti HIGH kalau slot terbaca terbalik
const byte KARTU_DAFTAR[4] = {0x05, 0x3C, 0x80, 0x05};

const int TUTUP_US = 500, BUKA_US = 1450;  // posisi palang
const unsigned long BUKA_MS = 4000;

const char WIFI_NAMA[] = "SmartParking", WIFI_SANDI[] = "parkir1234";

MFRC522 rfid(PIN_SS, MFRC522::UNUSED_PIN);
WebServer server(80);
bool rfidOk = false;

// 5 tempelan kartu terakhir, indeks 0 = terbaru
struct Catatan {
  char uid[32];
  const char *hasil;
  unsigned long waktu;
};
Catatan riwayat[5];
int jumlahCatatan = 0;

void catat(const char *uid, const char *hasil) {
  for (int i = 4; i > 0; i--) riwayat[i] = riwayat[i - 1];
  snprintf(riwayat[0].uid, sizeof(riwayat[0].uid), "%s", uid);
  riwayat[0].hasil = hasil;
  riwayat[0].waktu = millis();
  if (jumlahCatatan < 5) jumlahCatatan++;
}
bool terbuka = false;
unsigned long waktuBuka = 0;
bool terisi = false;
unsigned long waktuBerubah = 0;

void servoUs(int us) {
  ledcWrite(PIN_SERVO, (uint32_t)us * 65536UL / 20000UL);  // 50 Hz, 16 bit
}

void kirimStatus() {
  String j = String("{\"terisi\":") + (terisi ? "true" : "false") + ",\"terbuka\":" + (terbuka ? "true" : "false") +
             ",\"rfid\":" + (rfidOk ? "true" : "false") + ",\"log\":[";
  for (int i = 0; i < jumlahCatatan; i++) {
    if (i) j += ',';
    j += String("{\"uid\":\"") + riwayat[i].uid + "\",\"hasil\":\"" + riwayat[i].hasil +
         "\",\"detik\":" + (millis() - riwayat[i].waktu) / 1000 + "}";
  }
  j += "]}";
  server.send(200, "application/json", j);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TCRT, INPUT);
  pinMode(PIN_HIJAU, OUTPUT);
  pinMode(PIN_MERAH, OUTPUT);
  ledcAttach(PIN_SERVO, 50, 16);
  servoUs(TUTUP_US);

  pinMode(PIN_RST, OUTPUT);  // RST digerakkan sendiri
  digitalWrite(PIN_RST, LOW);
  delay(1);
  digitalWrite(PIN_RST, HIGH);
  delay(50);
  SPI.begin(18, 19, 23, PIN_SS);
  rfid.PCD_Init();

  byte versi = rfid.PCD_ReadRegister(MFRC522::VersionReg);
  Serial.printf("\nRC522 versi 0x%02X %s\n", versi, (versi == 0x00 || versi == 0xFF) ? "(TIDAK TERBACA, cek kabel)" : "(OK)");
  rfidOk = versi != 0x00 && versi != 0xFF;
  terisi = digitalRead(PIN_TCRT) == LEVEL_TERISI;

  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_NAMA, WIFI_SANDI);
  server.on("/", [] { server.send(200, "text/html; charset=utf-8", HALAMAN); });
  server.on("/api", kirimStatus);
  server.begin();
  Serial.printf("Dashboard: WiFi \"%s\", buka http://%s\n", WIFI_NAMA, WiFi.softAPIP().toString().c_str());
  Serial.println("Tempelkan kartu");
}

void loop() {
  server.handleClient();

  // Slot: berubah kalau sensor stabil 0,5 detik
  bool baca = digitalRead(PIN_TCRT) == LEVEL_TERISI;
  if (baca == terisi) {
    waktuBerubah = millis();
  } else if (millis() - waktuBerubah >= 500) {
    terisi = baca;
    Serial.println(terisi ? "Slot TERISI" : "Slot KOSONG");
  }
  digitalWrite(PIN_HIJAU, !terisi);
  digitalWrite(PIN_MERAH, terisi);

  if (terbuka && millis() - waktuBuka >= BUKA_MS) {
    terbuka = false;
    servoUs(TUTUP_US);
    Serial.println("Palang tertutup");
  }

  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;
  char uid[32] = "";
  for (byte i = 0; i < rfid.uid.size && i < 10; i++)
    snprintf(uid + strlen(uid), sizeof(uid) - strlen(uid), "%s%02X", i ? " " : "", rfid.uid.uidByte[i]);

  const char *hasil;
  if (rfid.uid.size != 4 || memcmp(rfid.uid.uidByte, KARTU_DAFTAR, 4) != 0) {
    hasil = "DITOLAK";
  } else if (terisi) {
    hasil = "PENUH";
  } else {
    hasil = "DITERIMA";
    servoUs(BUKA_US);
    terbuka = true;
    waktuBuka = millis();
  }
  Serial.printf("Kartu %s: %s\n", uid, hasil);
  catat(uid, hasil);
  rfid.PICC_HaltA();
}
