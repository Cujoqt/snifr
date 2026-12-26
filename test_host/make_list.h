// Builds a camera list in memory, in the layout described in cameras.h.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "cameras.h"
using namespace snifr;
struct Cam { double lat, lon; int dir; CamKind kind; };
static std::vector<uint8_t> packList(std::vector<Cam> v, uint32_t date) {
  std::sort(v.begin(), v.end(), [](const Cam& a, const Cam& b) { int x = floor(a.lat * 10), y = floor(b.lat * 10); return x != y ? x < y : a.lon < b.lon; });
  int first = v.empty() ? 0 : floor(v[0].lat * 10), rows = v.empty() ? 0 : (int)floor(v.back().lat * 10) - first + 1;
  std::vector<uint8_t> o; auto p = [&](uint32_t x, int n) { while (n--) { o.push_back(x); x >>= 8; } };
  std::vector<uint32_t> idx(rows + 1); size_t k = 0; for (int r = 0; r < rows; r++) { idx[r] = k; while (k < v.size() && (int)floor(v[k].lat * 10) == first + r) k++; } idx[rows] = k;
  for (auto i : idx) p(i, 4); for (auto& c : v) { p((int32_t)lround(c.lat * 1e6), 4); p((int32_t)lround(c.lon * 1e6), 4); p(c.dir < 0 ? 255 : c.dir / 2, 1); p((int)c.kind, 1); }
  std::vector<uint8_t> body = o; o.clear(); for (char c : std::string("SNIFRCAM")) o.push_back(c); p(1, 2); p(10, 2); p(v.size(), 4); p(date, 4); p((uint16_t)(int16_t)first, 2); p(rows, 2); p(crc32(body.data(), body.size(), crc32(o.data(), 24)), 4);
  std::string who = "(c) OpenStreetMap contributors, ODbL"; who.resize(36); for (char c : who) o.push_back(c); o.insert(o.end(), body.begin(), body.end()); return o;
}
