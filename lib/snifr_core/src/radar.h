// Works out rough directions from one slow turn: your body blocks the signal when it is behind you.
#pragma once
#include <stdint.h>
namespace snifr {
enum class Side : uint8_t { Found, TooFew, Unclear };

class Direction {
 public:
  void add(float headingDeg, int rssi);
  Side solve(float& angleDeg) const;  // 0 = where you faced at the start, 90 = to the right
  float strongestAt() const { return bestAt_; }
  int count() const { return n_; }
 private:
  int n_ = 0, best_ = -999;
  float bestAt_ = 0;
  uint8_t sectors_ = 0;               // which eighths of the turn had a reading
  double c_ = 0, s_ = 0, cc_ = 0, ss_ = 0, cs_ = 0, r_ = 0, rc_ = 0, rs_ = 0, rr_ = 0;
};
const char* sideName(float angleDeg);

// Adds up how far you have turned, whichever way up the motion chip sits.
class TurnMeter {
 public:
  void update(const float accel[3], const float gyroDps[3], uint32_t now);
  void start() { heading_ = 0; turning_ = true; }
  void stop() { turning_ = false; }
  float heading() const { return heading_; }  // degrees, right is positive, not wrapped
 private:
  float bias_[3] = {0, 0, 0}, lo_[3], hi_[3], sum_[3], heading_ = 0;
  int n_ = 0;
  uint32_t last_ = 0, window_ = 0;
  bool turning_ = false, first_ = true;
};
}  // namespace snifr
