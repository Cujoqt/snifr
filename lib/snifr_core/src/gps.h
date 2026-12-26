// Reads the text a small GPS sends. The position stays in memory only: Snifr never saves or sends it.
#pragma once
#include <stddef.h>
#include <stdint.h>
namespace snifr {
class Gps {
 public:
  void feed(char c, uint32_t now);
  bool connected(uint32_t now) const { return talked_ && now - talkedAt_ < 5000; }
  bool hasFix(uint32_t now) const { return fix_ && now - fixAt_ < 10000; }
  double lat() const { return lat_; }
  double lon() const { return lon_; }
  uint32_t date() const { return date_; }  // YYYYMMDD, 0 if unknown
 private:
  char buf_[100];
  size_t n_ = 0;
  bool skip_ = true, talked_ = false, fix_ = false;
  uint32_t talkedAt_ = 0, fixAt_ = 0, date_ = 0;
  double lat_ = 0, lon_ = 0;
  void line(uint32_t now);
};
// GPS parts differ in how fast they talk, so try the common speeds until one makes sense.
class GpsSpeed {
 public:
  uint32_t now() const { const uint32_t speeds[] = {9600, 38400, 115200, 57600}; return speeds[at_]; }
  bool step(bool talks, uint32_t now) {  // true when the wire must change to the new speed
    if (talks || !started_) { started_ = true; since_ = now; return false; }
    if (now - since_ < 3000) return false;
    since_ = now; at_ = (at_ + 1) % 4;
    return true;
  }
 private:
  uint8_t at_ = 0;
  bool started_ = false;
  uint32_t since_ = 0;
};
}  // namespace snifr
