// Logika murni tanpa ketergantungan Arduino, supaya bisa diuji di laptop
// (lihat test/test_logic.cpp).
#pragma once
#include <stdint.h>
#include <string.h>

// ---------- Debounce ----------
struct Debouncer {
  bool stable = false;
  bool candidate = false;
  uint32_t since = 0;

  void begin(bool raw, uint32_t now) {
    stable = candidate = raw;
    since = now;
  }
  // true jika nilai stabil baru saja berubah
  bool update(bool raw, uint32_t now, uint32_t holdMs) {
    if (raw != candidate) {
      candidate = raw;
      since = now;
    }
    if (candidate != stable && now - since >= holdMs) {
      stable = candidate;
      return true;
    }
    return false;
  }
};

// ---------- Kapasitas ----------
// Memakai nilai terbesar dari hitungan gerbang dan sensor, jadi mobil yang
// sudah masuk tetapi belum parkir tetap memakan jatah slot.
inline uint8_t freeSlots(uint8_t total, uint8_t cars, uint8_t occupied) {
  uint8_t used = cars > occupied ? cars : occupied;
  return used >= total ? 0 : total - used;
}

inline uint8_t installedCount(const bool *installed, uint8_t total) {
  uint8_t n = 0;
  for (uint8_t i = 0; i < total; i++) n += installed[i];
  return n;
}

// Tanpa sensor keluar, hitungan gerbang tidak pernah berkurang, jadi hanya
// sensor slot yang dipakai.
inline uint8_t lotFree(uint8_t capacity, uint8_t cars, uint8_t occupied, bool useGateCount) {
  return freeSlots(capacity, useGateCount ? cars : 0, occupied);
}

// true jika hitungan gerbang dan sensor berbeda lebih lama dari limitMs
struct MismatchMonitor {
  bool differs = false;
  uint32_t since = 0;

  bool update(uint8_t cars, uint8_t occupied, uint32_t now, uint32_t limitMs) {
    if (cars == occupied) {
      differs = false;
      return false;
    }
    if (!differs) {
      differs = true;
      since = now;
    }
    return now - since > limitMs;
  }
};

// ---------- UID kartu ----------
struct Uid {
  uint8_t len = 0;
  uint8_t bytes[10] = {0};
  bool operator==(const Uid &o) const {
    return len == o.len && memcmp(bytes, o.bytes, len) == 0;
  }
};

// Menerima "05 3C 80 05", "05:3C:80:05", atau "053C8005". Panjang sah: 4, 7, 10 byte.
inline bool parseUid(const char *s, Uid &out) {
  Uid u;
  int nibbles = 0;
  for (; *s; s++) {
    char c = *s;
    int v;
    if (c >= '0' && c <= '9') {
      v = c - '0';
    } else if (c >= 'A' && c <= 'F') {
      v = c - 'A' + 10;
    } else if (c >= 'a' && c <= 'f') {
      v = c - 'a' + 10;
    } else if (c == ' ' || c == ':' || c == '-') {
      if (nibbles % 2) return false;
      continue;
    } else {
      return false;
    }
    if (nibbles >= 20) return false;
    u.bytes[nibbles / 2] = (u.bytes[nibbles / 2] << 4) | v;
    nibbles++;
  }
  if (nibbles != 8 && nibbles != 14 && nibbles != 20) return false;
  u.len = nibbles / 2;
  out = u;
  return true;
}

// ---------- FSM gerbang masuk ----------
enum class EntryState : uint8_t { MENUNGGU, CEK_KARTU, CEK_SLOT, TERBUKA, DITOLAK, PENUH, MODE_DAFTAR };
enum class EntryEvent : uint8_t {
  NONE,
  OPENED,
  CLOSED,
  DENIED,
  FULL,
  READY,  // selesai menampilkan DITOLAK / PENUH
  ENROLL_START,
  ENROLL_CARD,
  ENROLL_END
};

struct EntryInput {
  uint32_t now = 0;
  bool card = false;          // ada kartu baru terbaca
  bool registered = false;    // kartu tersebut terdaftar
  uint8_t free = 0;           // slot kosong
  bool enrollToggle = false;  // tombol BOOT / perintah ENROLL
};

struct EntryFsm {
  EntryState state = EntryState::MENUNGGU;
  uint32_t since = 0;
  bool cardOk = false;

  void go(EntryState s, uint32_t now) {
    state = s;
    since = now;
  }

  // Dibuka operator: tidak menambah hitungan mobil. Ditolak jika sedang mode daftar.
  bool manualOpen(uint32_t now) {
    if (state == EntryState::MODE_DAFTAR) return false;
    go(EntryState::TERBUKA, now);
    return true;
  }

  EntryEvent update(const EntryInput &in, uint32_t gateMs, uint32_t noticeMs, uint32_t enrollMs) {
    uint32_t elapsed = in.now - since;
    switch (state) {
      case EntryState::MENUNGGU:
        if (in.enrollToggle) {
          go(EntryState::MODE_DAFTAR, in.now);
          return EntryEvent::ENROLL_START;
        }
        if (in.card) {
          cardOk = in.registered;
          go(EntryState::CEK_KARTU, in.now);
        }
        break;
      case EntryState::CEK_KARTU:
        if (cardOk) {
          go(EntryState::CEK_SLOT, in.now);
          break;
        }
        go(EntryState::DITOLAK, in.now);
        return EntryEvent::DENIED;
      case EntryState::CEK_SLOT:
        if (in.free > 0) {
          go(EntryState::TERBUKA, in.now);
          return EntryEvent::OPENED;
        }
        go(EntryState::PENUH, in.now);
        return EntryEvent::FULL;
      case EntryState::TERBUKA:
        if (elapsed >= gateMs) {
          go(EntryState::MENUNGGU, in.now);
          return EntryEvent::CLOSED;
        }
        break;
      case EntryState::DITOLAK:
      case EntryState::PENUH:
        if (elapsed >= noticeMs) {
          go(EntryState::MENUNGGU, in.now);
          return EntryEvent::READY;
        }
        break;
      case EntryState::MODE_DAFTAR:
        if (in.card) {
          go(EntryState::MENUNGGU, in.now);
          return EntryEvent::ENROLL_CARD;
        }
        if (in.enrollToggle || elapsed >= enrollMs) {
          go(EntryState::MENUNGGU, in.now);
          return EntryEvent::ENROLL_END;
        }
        break;
    }
    return EntryEvent::NONE;
  }
};

inline const char *entryStateName(EntryState s) {
  switch (s) {
    case EntryState::MENUNGGU: return "MENUNGGU";
    case EntryState::CEK_KARTU: return "CEK KARTU";
    case EntryState::CEK_SLOT: return "CEK SLOT";
    case EntryState::TERBUKA: return "TERBUKA";
    case EntryState::DITOLAK: return "DITOLAK";
    case EntryState::PENUH: return "PENUH";
    case EntryState::MODE_DAFTAR: return "MODE DAFTAR";
  }
  return "?";
}

// ---------- Gerbang keluar ----------
enum class ExitEvent : uint8_t { NONE, CAR, CLOSED };

struct ExitGate {
  bool open = false;
  bool armed = true;  // siap menghitung mobil berikutnya
  uint32_t openSince = 0;
  uint32_t lastBlocked = 0;

  void manualOpen(uint32_t now) {
    open = true;
    openSince = now;
  }

  // edge: interrupt terjadi sejak panggilan terakhir; blocked: level sensor saat ini.
  // Edge tanpa level = gangguan sesaat, diabaikan.
  ExitEvent update(bool edge, bool blocked, uint32_t now, uint32_t gateMs, uint32_t rearmMs) {
    if (blocked) {
      lastBlocked = now;
      if (open) openSince = now;  // jangan menutup selama mobil di depan sensor
      if (edge && armed) {
        armed = false;
        manualOpen(now);
        return ExitEvent::CAR;
      }
    } else if (!armed && now - lastBlocked >= rearmMs) {
      armed = true;
    }
    if (open && now - openSince >= gateMs) {
      open = false;
      return ExitEvent::CLOSED;
    }
    return ExitEvent::NONE;
  }
};
