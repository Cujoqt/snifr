// The Bluetooth board's short memory: joins repeated adverts and paces what goes over the wire.
#pragma once
#include "adv.h"
namespace snifr {
class DeviceTable {
 public:
  static constexpr int N = 96;
  static constexpr uint32_t GAP_MS = 250;  // per device, so the radar gets several readings a second
  void heard(const Addr& a, int rssi, const AdvInfo& i, uint32_t now) {
    int at = 0;
    for (int k = 0; k < N; k++) {
      if (it_[k].used && it_[k].s.addr == a) { at = k; break; }
      if (it_[at].used && (!it_[k].used || since(now, it_[k].at) > since(now, it_[at].at))) at = k;
    }
    Item& t = it_[at];
    if (!t.used || t.s.addr != a) {
      t = Item();
      t.used = true; t.s.radio = Radio::Ble; t.s.addr = a; t.sentAt = now - GAP_MS;
    }
    t.at = now; t.fresh = true; t.s.rssi = (int8_t)rssi;
    if (i.name[0]) memcpy(t.s.name, i.name, sizeof t.s.name);
    if (i.tracker != Tracker::None) t.s.tracker = i.tracker;
    if (i.clue != Clue::None && !(isStrong(t.s.clue) && !isStrong(i.clue))) t.s.clue = i.clue;
  }
  bool next(Sighting& out, uint32_t now) {
    for (int k = 0; k < N; k++) {
      Item& t = it_[turn_];
      turn_ = (turn_ + 1) % N;
      if (t.used && t.fresh && since(now, t.sentAt) >= GAP_MS) { t.fresh = false; t.sentAt = now; out = t.s; return true; }
    }
    return false;
  }
 private:
  struct Item { bool used = false, fresh = false; uint32_t at = 0, sentAt = 0; Sighting s; };
  Item it_[N];
  int turn_ = 0;
};
}  // namespace snifr
