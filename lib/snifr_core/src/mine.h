// The tracker addresses saved as "mine". The only thing Snifr keeps when it is off.
#pragma once
#include "types.h"
namespace snifr {
class MineList {
 public:
  static constexpr int N = 8;
  bool has(const Addr& a) const { return find(a) >= 0; }
  void add(const Addr& a) {
    if (has(a)) return;
    if (n_ == N) drop(0);  // the oldest
    a_[n_++] = a;
  }
  void remove(const Addr& a) { int i = find(a); if (i >= 0) drop(i); }
  int count() const { return n_; }
  const uint8_t* data() const { return a_[0].b; }
  size_t bytes() const { return n_ * sizeof(Addr); }
  void load(const uint8_t* p, size_t n) {
    n_ = 0;
    if (n % sizeof(Addr) || n > sizeof a_) return;
    memcpy(a_, p, n);
    n_ = (int)(n / sizeof(Addr));
  }
 private:
  Addr a_[N] = {};
  int n_ = 0;
  int find(const Addr& a) const { for (int i = 0; i < n_; i++) if (a_[i] == a) return i; return -1; }
  void drop(int i) { for (; i + 1 < n_; i++) a_[i] = a_[i + 1]; n_--; }
};
static_assert(sizeof(Addr) == 6, "saved format");
}  // namespace snifr
