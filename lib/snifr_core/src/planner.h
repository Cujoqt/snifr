// Decides what the one Wi-Fi radio does next. It only ever receives.
#pragma once
#include <stdint.h>
namespace snifr {
enum class RadioMode : uint8_t { Normal, RadarTurn, FlockView };
struct RadioJob { bool scan; uint8_t channel; uint16_t ms; };
class Planner {
 public:
  // used: bit n set if a listed network is on channel n
  RadioJob next(RadioMode m, uint16_t used) {
    if (m == RadioMode::FlockView) {
      static const uint8_t HOP[3] = {11, 6, 1};
      RadioJob j{false, HOP[hop_], 250};
      hop_ = (hop_ + 1) % 3;
      listenNext_ = false;
      return j;
    }
    hop_ = 0;
    if (m == RadioMode::RadarTurn || !listenNext_) { listenNext_ = m == RadioMode::Normal; return {true, 0, 0}; }
    listenNext_ = false;
    used |= 1u << 1 | 1u << 6 | 1u << 11;
    do chan_ = chan_ % 13 + 1; while (!(used >> chan_ & 1));
    return {false, chan_, 1000};
  }
 private:
  uint8_t hop_ = 0, chan_ = 0;
  bool listenNext_ = false;
};
}  // namespace snifr
