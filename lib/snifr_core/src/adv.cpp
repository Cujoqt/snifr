#include "adv.h"
namespace snifr {

static bool digit(char c) { return c >= '0' && c <= '9'; }

static void better(Clue& have, Clue c) { if (have == Clue::None || (!isStrong(have) && isStrong(c))) have = c; }

static void readName(const uint8_t* d, size_t n, AdvInfo& o) {
  plainName((const char*)d, n, o.name, sizeof o.name);
  if (!strcmp(o.name, "FS Ext Battery")) better(o.clue, Clue::BleName);
  if (n == 18 && !memcmp(d, "Penguin-", 8)) {
    size_t i = 8;
    while (i < 18 && digit((char)d[i])) i++;
    if (i == 18) better(o.clue, Clue::BleName);
  }
}

// Apple's Find My format, as described by github.com/malmeloo/FindMy.py.
static void readApple(const uint8_t* d, size_t n, AdvInfo& o) {
  for (size_t i = 0; i + 2 <= n;) {
    uint8_t type = d[i], len = d[i + 1];
    if (i + 2 + len > n) return;
    if (type == 0x12 && len >= 1) {
      int kind = (d[i + 2] >> 4) & 3;                 // 1 = AirTag, 2 = other Find My tag
      if (kind == 1 || kind == 2) {
        if (len == 0x19) o.tracker = Tracker::Separated;
        else if (len == 0x02) o.tracker = Tracker::OwnerNear;
      }
    }
    i += 2 + len;
  }
}

static void readMaker(const uint8_t* d, size_t n, AdvInfo& o) {
  if (n < 2) return;
  uint16_t id = d[0] | d[1] << 8;
  if (id == 0x004C) readApple(d + 2, n - 2, o);
  if (id != 0x09C8) return;
  better(o.clue, Clue::BleMaker);
  for (size_t i = 2; i + 8 <= n; i++) {              // a serial: TN and at least six digits
    if (d[i] != 'T' || d[i + 1] != 'N') continue;
    size_t k = 0;
    while (k < 6 && digit((char)d[i + 2 + k])) k++;
    if (k == 6) better(o.clue, Clue::BleSerial);
  }
}

AdvInfo parseAdv(const uint8_t* p, size_t n) {
  static const uint8_t FLOCK_SERVICE[16] = {0x6f, 0x2e, 0x17, 0xdf, 0x14, 0x18, 0xe5, 0x9f, 0xa8, 0x46, 0x32, 0x95, 0x38, 0xbb, 0xcc, 0xe8};
  AdvInfo o;
  for (size_t i = 0; i < n;) {
    size_t len = p[i];
    if (len == 0) { i++; continue; }
    if (i + 1 + len > n) break;
    uint8_t type = p[i + 1];
    const uint8_t* d = p + i + 2;
    size_t dn = len - 1;
    switch (type) {
      case 0x08: if (o.name[0]) break;  // a short name only counts if there is no full one
      // fall through
      case 0x09: readName(d, dn, o); break;
      case 0x06: case 0x07:
        for (size_t k = 0; k + 16 <= dn; k += 16) if (!memcmp(d + k, FLOCK_SERVICE, 16)) better(o.clue, Clue::BleService);
        break;
      case 0x21: if (dn >= 16 && !memcmp(d, FLOCK_SERVICE, 16)) better(o.clue, Clue::BleService); break;
      case 0x16:  // service 0xFCB2, the shared unwanted-tracker format; bit 0 after the network ID = owner near
        if (dn >= 4 && d[0] == 0xB2 && d[1] == 0xFC) o.tracker = d[3] & 1 ? Tracker::OwnerNear : Tracker::Separated;
        break;
      case 0xFF: readMaker(d, dn, o); break;
    }
    i += 1 + len;
  }
  return o;
}
}  // namespace snifr
