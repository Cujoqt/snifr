#include "trackers.h"
namespace snifr {

void TrackerWatch::heard(const Addr& a, uint32_t now) {
  int free = 0;
  for (int i = 0; i < N; i++) {
    Item& t = it_[i];
    if (t.used && since(now, t.last) > TRACKER_GAP_MS) t.used = false;
    if (t.used && t.addr == a) { t.last = now; return; }
    if (it_[free].used && (!t.used || since(now, t.last) > since(now, it_[free].last))) free = i;
  }
  it_[free] = {true, false, a, now, now};
}

void TrackerWatch::forget(const Addr& a) { for (auto& t : it_) if (t.used && t.addr == a) t.used = false; }

bool TrackerWatch::due(uint32_t now, Addr& out) {
  for (auto& t : it_)
    if (t.used && !t.warned && since(t.last, t.first) >= TRACKER_STAY_MS && since(now, t.last) <= TRACKER_GAP_MS) { t.warned = true; out = t.addr; return true; }
  return false;
}

int TrackerWatch::minutes(const Addr& a, uint32_t now) const {
  for (auto& t : it_) if (t.used && t.addr == a) return since(now, t.first) / 60000;
  return 0;
}

bool QuietList::allow(const Addr& a, uint32_t now) {
  int free = 0;
  for (int i = 0; i < N; i++) {
    Item& t = it_[i];
    if (t.used && since(now, t.at) >= REPEAT_QUIET_MS) t.used = false;
    if (t.used && t.addr == a) return false;
    if (it_[free].used && (!t.used || since(now, t.at) > since(now, it_[free].at))) free = i;
  }
  it_[free] = {true, a, now};
  return true;
}
}  // namespace snifr
