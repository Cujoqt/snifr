#include "cameras.h"
#include <math.h>
#include <string.h>
namespace snifr {
static const double RAD = M_PI / 180, METERS_PER_DEG = 111195;
static const size_t HEAD = 64, REC = 10;

static uint16_t u16(const uint8_t* p) { return p[0] | p[1] << 8; }
static uint32_t u32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }

uint32_t crc32(const uint8_t* p, size_t n, uint32_t before) {
  static uint32_t t[256];
  if (!t[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xEDB88320u : c >> 1; t[i] = c; }
  uint32_t c = ~before;
  while (n--) c = t[(c ^ *p++) & 255] ^ c >> 8;
  return ~c;
}

bool CameraList::load(const uint8_t* p, size_t n) {
  *this = CameraList();
  if (n < HEAD || memcmp(p, "SNIFRCAM", 8) || u16(p + 8) != 1 || u16(p + 10) != REC) return false;
  uint32_t count = u32(p + 12), rows = u16(p + 22);
  if (count > 1000000 || rows > 1800) return false;
  size_t indexLen = (rows + 1) * 4, len = indexLen + count * REC;
  if (len > n - HEAD || crc32(p + HEAD, len, crc32(p, 24)) != u32(p + 24)) return false;
  const uint8_t* ix = p + HEAD;
  for (uint32_t r = 0; r < rows; r++) if (u32(ix + 4 * r) > u32(ix + 4 * r + 4)) return false;
  if (u32(ix + 4 * rows) != count) return false;
  index_ = ix; cams_ = ix + indexLen;
  count_ = (int)count; rows_ = (int)rows; first_ = (int16_t)u16(p + 20); date_ = u32(p + 16);
  return true;
}

int CameraList::nearest(double lat, double lon, double range, Near* out, int max, int& total) const {
  looked_ = total = 0;
  double shrink = cos(lat * RAD);
  if (!count_ || shrink < 0.05) return 0;
  int n = 0;
  double dLat = range / METERS_PER_DEG, dLon = dLat / shrink * 1.01;
  int r0 = (int)floor((lat - dLat) * 10) - first_, r1 = (int)floor((lat + dLat) * 10) - first_;
  int32_t west = (int32_t)floor((lon - dLon) * 1e6), east = (int32_t)ceil((lon + dLon) * 1e6);
  for (int r = r0 < 0 ? 0 : r0; r <= r1 && r < rows_; r++) {
    uint32_t a = u32(index_ + 4 * r), end = u32(index_ + 4 * r + 4), b = end;
    while (a < b) {  // jump to the west edge of the box
      uint32_t m = (a + b) / 2;
      if ((int32_t)u32(cams_ + m * REC + 4) < west) a = m + 1; else b = m;
    }
    for (; a < end; a++) {
      const uint8_t* c = cams_ + a * REC;
      int32_t cLat = (int32_t)u32(c), cLon = (int32_t)u32(c + 4);
      if (cLon > east) break;
      looked_++;
      double y = (cLat * 1e-6 - lat) * METERS_PER_DEG;
      double x = (cLon * 1e-6 - lon) * METERS_PER_DEG * cos((cLat * 1e-6 + lat) / 2 * RAD);
      double d = sqrt(x * x + y * y);
      if (d > range) continue;
      total++;
      if (max < 1 || (n == max && d >= out[n - 1].meters)) continue;
      int i = n < max ? n++ : n - 1;
      for (; i > 0 && out[i - 1].meters > d; i--) out[i] = out[i - 1];
      double way = atan2(x, y) / RAD;
      out[i] = {(float)d, (float)(way < 0 ? way + 360 : way), c[8] == 255 ? -1 : c[8] * 2, c[9] <= 2 ? (CamKind)c[9] : CamKind::Unknown, cLat, cLon};
    }
  }
  return n;
}

const char* compassWord(float b) {
  static const char* W[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
  return W[(int)((b + 22.5f) / 45) & 7];
}

static int dayNumber(uint32_t d) {  // days since 1 March of year 0
  int y = d / 10000, m = d / 100 % 100, day = d % 100;
  if (m < 3) { m += 12; y--; }
  return 365 * y + y / 4 - y / 100 + y / 400 + (153 * (m - 3) + 2) / 5 + day;
}
int daysBetween(uint32_t a, uint32_t b) { return dayNumber(b) - dayNumber(a); }
int listAgeDays(uint32_t list, uint32_t today) {
  if (!today || !list) return -1;
  int d = daysBetween(list, today);
  while (d < -1) d += 1024 * 7;  // older GPS chips can be 1024 weeks behind
  return d < 0 ? 0 : d;
}
}  // namespace snifr
