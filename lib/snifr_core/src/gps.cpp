#include "gps.h"
#include <stdlib.h>
#include <string.h>
namespace snifr {

void Gps::feed(char c, uint32_t now) {
  if (c == '$') { n_ = 0; skip_ = false; return; }
  if (skip_) return;
  if (c == '\r' || c == '\n') { buf_[n_] = 0; skip_ = true; line(now); return; }
  if (n_ + 1 >= sizeof buf_) skip_ = true;
  else buf_[n_++] = c;
}

static int hex(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }

// "4807.038" with "N" is 48 degrees and 7.038 minutes.
static bool angle(const char* v, const char* side, char neg, double max, double& out) {
  char* end;
  double x = strtod(v, &end);
  if (end == v || *end || x < 0 || !side[0] || side[1]) return false;
  double deg = (int)(x / 100), min = x - deg * 100;
  out = deg + min / 60;
  if (min >= 60 || out > max) return false;
  if (side[0] == neg) out = -out;
  return true;
}

void Gps::line(uint32_t now) {
  if (n_ < 9 || buf_[n_ - 3] != '*') return;
  uint8_t sum = 0;
  for (size_t i = 0; i < n_ - 3; i++) sum ^= (uint8_t)buf_[i];
  if (hex(buf_[n_ - 2]) * 16 + hex(buf_[n_ - 1]) != sum || hex(buf_[n_ - 1]) < 0) return;
  talked_ = true; talkedAt_ = now;
  if (strncmp(buf_ + 2, "RMC,", 4)) return;  // this one line holds position, date and whether there is a fix
  buf_[n_ - 3] = 0;
  char* f[10] = {};
  int k = 0;
  for (char* p = buf_; k < 10; k++) {
    f[k] = p;
    p = strchr(p, ',');
    if (!p) { k++; break; }
    *p++ = 0;
  }
  if (k < 10) return;
  double la, lo;
  if (f[2][0] != 'A' || !angle(f[3], f[4], 'S', 90, la) || !angle(f[5], f[6], 'W', 180, lo)) { fix_ = false; return; }
  lat_ = la; lon_ = lo; fix_ = true; fixAt_ = now;
  if (strlen(f[9]) == 6) { long d = strtol(f[9], nullptr, 10); date_ = (uint32_t)((2000 + d % 100) * 10000 + d / 100 % 100 * 100 + d / 10000); }
}
}  // namespace snifr
