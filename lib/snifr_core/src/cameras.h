// The list of reported cameras, made by tools/camera_list.py from OpenStreetMap and loaded over USB.
// Data (c) OpenStreetMap contributors, ODbL. "Reported" means someone mapped it, not that it is there now.
//
// Layout, little-endian: 64-byte header (its checksum covers bytes 0-23 and everything after it), then one start number per 0.1 degree row of latitude (plus an end),
// then 10 bytes per camera sorted by row and longitude: lat, lon in millionths, facing / 2, kind.
#pragma once
#include <stddef.h>
#include <stdint.h>
namespace snifr {
constexpr double NEARBY_M = 8046.7;  // 5 miles

enum class CamKind : uint8_t { Unknown, Flock, Other };
struct Near { float meters; float bearing; int faces; CamKind kind; int32_t lat, lon; };  // faces -1 = not mapped

class CameraList {
 public:
  bool load(const uint8_t* p, size_t n);  // the data stays where it is (flash)
  int count() const { return count_; }
  uint32_t date() const { return date_; }  // YYYYMMDD of the download
  // Fills out with the closest ones within range, nearest first. total counts every one within range.
  int nearest(double lat, double lon, double rangeM, Near* out, int max, int& total) const;
  int looked() const { return looked_; }   // cameras checked by the last search
 private:
  const uint8_t *index_ = nullptr, *cams_ = nullptr;
  int count_ = 0, first_ = 0, rows_ = 0;
  uint32_t date_ = 0;
  mutable int looked_ = 0;
};
const char* compassWord(float bearing);
uint32_t crc32(const uint8_t* p, size_t n, uint32_t before = 0);
int daysBetween(uint32_t from, uint32_t to);        // both YYYYMMDD
int listAgeDays(uint32_t listDate, uint32_t today); // -1 if today is unknown
}  // namespace snifr
