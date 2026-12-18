// Uji logika di laptop, tanpa ESP32:
//   g++ -std=c++17 -Wall -Wextra test/test_logic.cpp -o test_logic && ./test_logic
#include <stdio.h>
#include "../SmartParking/logic.h"

static int failed = 0, total = 0;
#define CHECK(x) \
  do { \
    total++; \
    if (!(x)) { \
      failed++; \
      printf("GAGAL baris %d: %s\n", __LINE__, #x); \
    } \
  } while (0)

static const uint32_t GATE = 4000, NOTICE = 2000, ENROLL = 15000, REARM = 700;

static EntryEvent step(EntryFsm &f, uint32_t now, bool card = false, bool reg = false, uint8_t free = 4,
                       bool toggle = false) {
  EntryInput in;
  in.now = now;
  in.card = card;
  in.registered = reg;
  in.free = free;
  in.enrollToggle = toggle;
  return f.update(in, GATE, NOTICE, ENROLL);
}

static void entry() {
  {  // terdaftar + ada slot: terbuka lalu tertutup
    EntryFsm f;
    step(f, 100, true, true);
    CHECK(f.state == EntryState::CEK_KARTU);
    CHECK(step(f, 101) == EntryEvent::NONE);
    CHECK(f.state == EntryState::CEK_SLOT);
    CHECK(step(f, 102) == EntryEvent::OPENED);
    CHECK(step(f, 2000, true, true) == EntryEvent::NONE);  // kartu kedua saat terbuka diabaikan
    CHECK(step(f, 102 + GATE - 1) == EntryEvent::NONE);
    CHECK(step(f, 102 + GATE) == EntryEvent::CLOSED);
    CHECK(f.state == EntryState::MENUNGGU);
  }
  {  // tidak terdaftar: ditolak walau ada slot
    EntryFsm f;
    step(f, 0, true, false);
    CHECK(step(f, 1) == EntryEvent::DENIED);
    CHECK(step(f, 1 + NOTICE) == EntryEvent::READY);
  }
  {  // terdaftar tetapi penuh
    EntryFsm f;
    step(f, 0, true, true, 0);
    step(f, 1, false, false, 0);
    CHECK(step(f, 2, false, false, 0) == EntryEvent::FULL);
    CHECK(f.state == EntryState::PENUH);
  }
  {  // mode daftar: kartu, batal, habis waktu
    EntryFsm f;
    CHECK(step(f, 0, false, false, 4, true) == EntryEvent::ENROLL_START);
    CHECK(!f.manualOpen(1));
    CHECK(step(f, 10, true) == EntryEvent::ENROLL_CARD);
    CHECK(f.state == EntryState::MENUNGGU);
    step(f, 20, false, false, 4, true);
    CHECK(step(f, 30, false, false, 4, true) == EntryEvent::ENROLL_END);
    step(f, 100, false, false, 4, true);
    CHECK(step(f, 100 + ENROLL) == EntryEvent::ENROLL_END);
  }
  {  // buka manual tetap menutup sendiri
    EntryFsm f;
    CHECK(f.manualOpen(0));
    CHECK(step(f, GATE) == EntryEvent::CLOSED);
  }
  {  // millis() berputar ke 0
    EntryFsm f;
    f.manualOpen(0xFFFFFF00u);
    CHECK(step(f, 0x10) == EntryEvent::NONE);
    CHECK(step(f, 0xFFFFFF00u + GATE) == EntryEvent::CLOSED);
  }
}

static void exitGate() {
  {  // satu mobil dihitung sekali walau sinyal memantul
    ExitGate g;
    CHECK(g.update(true, true, 1000, GATE, REARM) == ExitEvent::CAR);
    CHECK(g.update(false, false, 1100, GATE, REARM) == ExitEvent::NONE);
    CHECK(g.update(true, true, 1200, GATE, REARM) == ExitEvent::NONE);
    CHECK(g.update(false, true, 9000, GATE, REARM) == ExitEvent::NONE);  // mobil berhenti: tetap terbuka
    CHECK(g.open);
    CHECK(g.update(false, false, 9000 + GATE, GATE, REARM) == ExitEvent::CLOSED);
    CHECK(g.update(true, true, 20000, GATE, REARM) == ExitEvent::CAR);
  }
  {  // mobil kedua saat palang masih terbuka tetap dihitung
    ExitGate g;
    g.update(true, true, 0, GATE, REARM);
    g.update(false, false, 500, GATE, REARM);
    g.update(false, false, 800, GATE, REARM);
    CHECK(g.update(true, true, 1500, GATE, REARM) == ExitEvent::CAR);
  }
  {  // gangguan sesaat tidak membuka palang
    ExitGate g;
    CHECK(g.update(true, false, 0, GATE, REARM) == ExitEvent::NONE);
    CHECK(!g.open);
  }
}

static void misc() {
  Debouncer d;
  d.begin(false, 0);
  CHECK(!d.update(true, 100, 500));
  CHECK(!d.update(false, 300, 500));
  CHECK(!d.update(true, 400, 500));
  CHECK(!d.update(true, 899, 500));
  CHECK(d.update(true, 900, 500));
  CHECK(d.stable);

  CHECK(freeSlots(4, 0, 0) == 4);
  CHECK(freeSlots(4, 4, 2) == 0);
  CHECK(freeSlots(4, 1, 3) == 1);
  CHECK(freeSlots(4, 5, 0) == 0);

  MismatchMonitor m;
  CHECK(!m.update(1, 0, 0, 10000));
  CHECK(!m.update(1, 0, 10000, 10000));
  CHECK(m.update(1, 0, 10001, 10000));
  CHECK(!m.update(1, 1, 10002, 10000));

  Uid a, b;
  CHECK(parseUid("05 3C 80 05", a) && a.len == 4 && a.bytes[1] == 0x3C);
  CHECK(parseUid("053c8005", b) && a == b);
  CHECK(parseUid("F1:AA:A9:9B", b) && !(a == b));
  CHECK(!parseUid("", b));
  CHECK(!parseUid("05 3C 80", b));
  CHECK(!parseUid("0 53C8005", b));
  CHECK(!parseUid("05 3C 80 ZZ", b));
  CHECK(!parseUid("0011223344556677889900", b));
}

static void lot() {
  const bool one[4] = {true, false, false, false};
  const bool all[4] = {true, true, true, true};
  CHECK(installedCount(one, 4) == 1);
  CHECK(installedCount(all, 4) == 4);
  CHECK(lotFree(1, 0, 0, false) == 1);  // kosong: hijau
  CHECK(lotFree(1, 0, 1, false) == 0);  // terisi: merah
  CHECK(lotFree(1, 3, 0, false) == 1);  // tanpa sensor keluar, hitungan gerbang diabaikan
  CHECK(lotFree(4, 4, 1, true) == 0);
  CHECK(lotFree(4, 1, 2, true) == 2);
}

int main() {
  lot();
  entry();
  exitGate();
  misc();
  printf("%d dari %d pemeriksaan lolos\n", total - failed, total);
  return failed ? 1 : 0;
}
