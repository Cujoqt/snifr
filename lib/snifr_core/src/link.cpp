#include "link.h"
#include <stdio.h>
namespace snifr {

static uint8_t crc8(const char* p, size_t n) {
  uint8_t c = 0x5A;
  while (n--) { c ^= (uint8_t)*p++; for (int i = 0; i < 8; i++) c = c & 0x80 ? (c << 1) ^ 0x07 : c << 1; }
  return c;
}
static int finish(char* out, size_t cap, int n) {
  if (n < 0 || (size_t)n + 5 > cap) return 0;
  return n + snprintf(out + n, cap - n, "*%02x\n", crc8(out, n));
}
int encodeDevice(const Sighting& s, char* out, size_t cap) {
  const uint8_t* b = s.addr.b;
  return finish(out, cap, snprintf(out, cap, "D %02x%02x%02x%02x%02x%02x %d %d %d %s", b[0], b[1], b[2], b[3], b[4], b[5], s.rssi, (int)s.tracker, (int)s.clue, s.name));
}
int encodeHeartbeat(char* out, size_t cap) { return finish(out, cap, snprintf(out, cap, "H")); }

LinkMsg LinkReader::feed(char c) {
  if (c == '\n') { LinkMsg m = skip_ ? LinkMsg::None : parse(); n_ = 0; skip_ = false; return m; }
  if (n_ + 1 >= sizeof buf_) skip_ = true;
  else buf_[n_++] = c;
  return LinkMsg::None;
}

LinkMsg LinkReader::parse() {
  buf_[n_] = 0;
  if (n_ < 4 || buf_[n_ - 3] != '*') return LinkMsg::None;
  char want[3];
  snprintf(want, sizeof want, "%02x", crc8(buf_, n_ - 3));
  if (want[0] != buf_[n_ - 2] || want[1] != buf_[n_ - 1]) return LinkMsg::None;
  buf_[n_ - 3] = 0;
  if (!strcmp(buf_, "H")) return LinkMsg::Heartbeat;
  unsigned a[6]; int rssi, tr, cl, at = 0;
  if (sscanf(buf_, "D %2x%2x%2x%2x%2x%2x %d %d %d%n", &a[0], &a[1], &a[2], &a[3], &a[4], &a[5], &rssi, &tr, &cl, &at) != 9 || !at) return LinkMsg::None;
  if (buf_[at] != ' ' || rssi < -127 || rssi > 20 || tr < 0 || tr > 2 || cl < 0 || cl > (int)Clue::BleMaker) return LinkMsg::None;
  dev_ = Sighting();
  dev_.radio = Radio::Ble;
  for (int i = 0; i < 6; i++) dev_.addr.b[i] = (uint8_t)a[i];
  dev_.rssi = (int8_t)rssi; dev_.tracker = (Tracker)tr; dev_.clue = (Clue)cl;
  plainName(buf_ + at + 1, strlen(buf_ + at + 1), dev_.name, sizeof dev_.name);
  return LinkMsg::Device;
}
}  // namespace snifr
