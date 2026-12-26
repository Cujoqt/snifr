// Counts "get off the network" frames per router during one listen.
#pragma once
#include "types.h"
namespace snifr {
constexpr int ATTACK_FRAMES = 10;  // first guess, tune on the real board
class AttackCounter {
 public:
  void add(const Addr& a) {
    int low = 0;
    for (int i = 0; i < N; i++) {
      if (count_[i] && addr_[i] == a) { count_[i]++; return; }
      if (count_[i] < count_[low]) low = i;
    }
    addr_[low] = a; count_[low] = 1;  // table full: the quietest router makes room
  }
  // Ends the listen. True if one router reached the limit; the count starts over either way.
  bool finish(Addr& out) {
    int best = 0;
    for (int i = 1; i < N; i++) if (count_[i] > count_[best]) best = i;
    bool hit = count_[best] >= ATTACK_FRAMES;
    if (hit) out = addr_[best];
    memset(count_, 0, sizeof count_);
    return hit;
  }
 private:
  static constexpr int N = 16;
  Addr addr_[N] = {};
  uint16_t count_[N] = {};
};
}  // namespace snifr
