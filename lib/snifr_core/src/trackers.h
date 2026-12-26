// Notices when the same tracker tag, away from its owner, stays around.
#pragma once
#include "types.h"
namespace snifr {
constexpr uint32_t TRACKER_STAY_MS = 10 * 60000;  // first guess, tune on the real board
constexpr uint32_t TRACKER_GAP_MS = 5 * 60000;    // a quiet spell this long starts the timer over
constexpr uint32_t REPEAT_QUIET_MS = 10 * 60000;  // don't repeat the same alert sooner than this

class TrackerWatch {
 public:
  void heard(const Addr& a, uint32_t now);
  void forget(const Addr& a);
  bool due(uint32_t now, Addr& out);  // true once per stay
  int minutes(const Addr& a, uint32_t now) const;
 private:
  struct Item { bool used, warned; Addr addr; uint32_t first, last; };
  static constexpr int N = 24;
  Item it_[N] = {};
};

// Remembers which addresses already had their alert.
class QuietList {
 public:
  bool allow(const Addr& a, uint32_t now);  // true if an alert is due, and starts the quiet time
 private:
  struct Item { bool used; Addr addr; uint32_t at; };
  static constexpr int N = 24;
  Item it_[N] = {};
};
}  // namespace snifr
