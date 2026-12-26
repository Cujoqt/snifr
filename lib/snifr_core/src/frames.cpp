#include "frames.h"
namespace snifr {

// Flock clues: the address list and the search fingerprint come from the flock-you project
// (github.com/colonelpanichacks/flock-you, MIT). See THIRD_PARTY.md. Not proven on a Snifr board.
static const uint8_t PREFIX[][3] = {
    {0x70, 0xc9, 0x4e}, {0x3c, 0x91, 0x80}, {0xd8, 0xf3, 0xbc}, {0x80, 0x30, 0x49}, {0xb8, 0x35, 0x32}, {0x14, 0x5a, 0xfc}, {0x74, 0x4c, 0xa1},
    {0x08, 0x3a, 0x88}, {0x9c, 0x2f, 0x9d}, {0xc0, 0x35, 0x32}, {0x94, 0x08, 0x53}, {0xe4, 0xaa, 0xea}, {0xf4, 0x6a, 0xdd}, {0xe0, 0x0a, 0xf6},
    {0x24, 0xb2, 0xb9}, {0x00, 0xf4, 0x8d}, {0xd0, 0x39, 0x57}, {0xe8, 0xd0, 0xfc}, {0xe0, 0x4f, 0x43}, {0xb8, 0x1e, 0xa4}, {0x70, 0x08, 0x94},
    {0x58, 0x00, 0xe3}, {0x5c, 0x93, 0xa2}, {0x64, 0x6e, 0x69}, {0x14, 0xb5, 0xcd}, {0x82, 0x6b, 0xf2}};

static bool registered(const uint8_t* a) { return a[0] == 0xb4 && a[1] == 0x1e && a[2] == 0x52; }  // Flock Safety's own prefix

static bool listed(const uint8_t* a) {
  for (auto& p : PREFIX) if (!memcmp(p, a, 3)) return true;
  return false;
}

// True for an empty network name followed by exactly these tags:
// 2,12,127,221:506f9a16030103,45,191,221:0050f208000000
static bool fingerprint(const uint8_t* p, size_t n) {
  static const uint8_t TAG[] = {2, 12, 127, 221, 45, 191, 221};
  static const uint8_t VENDOR[2][7] = {{0x50, 0x6f, 0x9a, 0x16, 0x03, 0x01, 0x03}, {0x00, 0x50, 0xf2, 0x08, 0x00, 0x00, 0x00}};
  size_t t = 0, v = 0;
  bool emptyName = false;
  for (size_t i = 0; i < n;) {
    if (i + 2 > n) return false;
    uint8_t tag = p[i], len = p[i + 1];
    if (i + 2 + len > n) return false;
    if (tag == 0) {
      if (len) return false;
      emptyName = true;
    } else {
      if (t == sizeof TAG || tag != TAG[t]) return false;
      if (tag == 221 && (len != 7 || memcmp(p + i + 2, VENDOR[v++], 7))) return false;
      t++;
    }
    i += 2 + len;
  }
  return emptyName && t == sizeof TAG;
}

FrameInfo inspectFrame(const uint8_t* f, size_t n) {
  FrameInfo o;
  if (n < 24 || (f[0] & 0x0F)) return o;  // management frames only
  const uint8_t *from = f + 10, *router = f + 16;
  if (registered(from) || registered(router)) {
    o.kind = FrameKind::Flock; o.clue = Clue::WifiAddress;
    memcpy(o.addr.b, registered(from) ? from : router, 6);
    return o;
  }
  if (f[0] == 0xC0 || f[0] == 0xA0) { o.kind = FrameKind::KickOff; memcpy(o.addr.b, router, 6); return o; }
  if (f[0] == 0x40 && listed(from)) {
    size_t head = f[1] & 0x80 ? 28 : 24;
    if (n > head && fingerprint(f + head, n - head)) { o.kind = FrameKind::Flock; o.clue = Clue::WifiProbe; memcpy(o.addr.b, from, 6); }
  }
  return o;
}

Clue clueForNetwork(const Addr& a, const char* name) {
  if (registered(a.b)) return Clue::WifiAddress;
  if (strlen(name) != 12 || memcmp(name, "Flock-", 6)) return Clue::None;
  for (int i = 6; i < 12; i++) {
    char c = name[i] | 0x20;
    if (!((name[i] >= '0' && name[i] <= '9') || (c >= 'a' && c <= 'f'))) return Clue::None;
  }
  return Clue::WifiName;
}
}  // namespace snifr
