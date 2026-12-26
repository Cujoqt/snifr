#include "signals.h"
#include <math.h>

namespace snifr {

void plainName(const char* in, size_t len, char* out, size_t cap) {
  size_t o = 0;
  for (size_t i = 0; i < len && in[i] && o + 1 < cap; i++) {
    uint8_t c = (uint8_t)in[i];
    if ((c & 0xC0) == 0x80) continue;  // the rest of a multi-byte character
    out[o++] = c >= 32 && c < 127 ? (char)c : '?';
  }
  out[o] = 0;
}

int Signal::level() const { return (int)lroundf(smooth); }

static bool flagged(const Signal& s) { return s.tracker == Tracker::Separated || isStrong(s.clue); }

const Signal* SignalList::find(Radio r, const Addr& a) const {
  int k = (int)r;
  for (int i = 0; i < n_[k]; i++) if (order_[k][i]->addr == a) return order_[k][i];
  return nullptr;
}

const Signal* SignalList::byId(uint32_t id) const {
  for (int k = 0; k < 2; k++) for (int i = 0; i < n_[k]; i++) if (order_[k][i]->id == id) return order_[k][i];
  return nullptr;
}

uint16_t SignalList::channelsInUse() const {
  uint16_t m = 0;
  for (int i = 0; i < n_[0]; i++) { uint8_t c = order_[0][i]->channel; if (order_[0][i]->network && c >= 1 && c <= 13) m |= 1u << c; }
  return m;
}

void SignalList::removeAt(int k, int i) {
  used_[k][order_[k][i] - slot_[k]] = false;
  for (int j = i + 1; j < n_[k]; j++) order_[k][j - 1] = order_[k][j];
  n_[k]--;
}

void SignalList::hear(const Sighting& s, uint32_t now) {
  int k = (int)s.radio;
  Signal* g = const_cast<Signal*>(find(s.radio, s.addr));
  if (!g) {
    if (n_[k] == LIST_MAX) {  // full: make room by dropping the weakest ordinary row
      int weak = -1;
      for (int i = 0; i < n_[k]; i++) if (!flagged(*order_[k][i]) && (weak < 0 || order_[k][i]->smooth <= order_[k][weak]->smooth)) weak = i;
      bool important = s.tracker == Tracker::Separated || isStrong(s.clue);
      if (weak < 0 || (!important && s.rssi <= order_[k][weak]->smooth)) return;
      removeAt(k, weak);
    }
    int f = 0;
    while (used_[k][f]) f++;
    used_[k][f] = true;
    g = &slot_[k][f];
    *g = Signal();
    static_cast<Sighting&>(*g) = s;
    g->id = nextId_++;
    g->smooth = s.rssi;
    memset(g->hist, NO_READING, sizeof g->hist);
    order_[k][n_[k]++] = g;
  } else {
    // Older readings fade over about two seconds, whatever the scan speed.
    float w = 1.0f - expf(-(float)since(now, g->lastHeard) / 2000.0f);
    if (w < 0.15f) w = 0.15f;
    g->smooth += w * (s.rssi - g->smooth);
    if (s.name[0]) memcpy(g->name, s.name, sizeof g->name);
    if (s.network) { g->network = true; g->channel = s.channel; g->locked = s.locked; }
    if (s.radio == Radio::Ble) g->tracker = s.tracker;
    if (s.clue != Clue::None && (!isStrong(g->clue) || isStrong(s.clue))) g->clue = s.clue;
  }
  g->raw = s.rssi;
  g->lastHeard = now;
}

void SignalList::tick(uint32_t now) {
  for (int k = 0; k < 2 && !keepAll_; k++)
    for (int i = n_[k] - 1; i >= 0; i--) {
      const Signal& s = *order_[k][i];
      bool flock = s.clue != Clue::None;
      if (flock && keepFlock_) continue;
      uint32_t limit = flock && k == 0 ? FLOCK_TIMEOUT_MS : ROW_TIMEOUT_MS;
      if (since(now, s.lastHeard) > limit) removeAt(k, i);
    }

  if (!started_) { started_ = true; lastSecond_ = now - 1000; }
  if (since(now, lastSecond_) > 60000) lastSecond_ = now - 60000;  // after a long pause, don't loop for ages
  while (since(now, lastSecond_) >= 1000) {
    lastSecond_ += 1000;
    for (int k = 0; k < 2; k++)
      for (int i = 0; i < n_[k]; i++) {
        Signal& s = *order_[k][i];
        // A Wi-Fi round takes about 3 seconds, so one reading stands for the seconds until the next.
        s.hist[s.histPos] = since(now, s.lastHeard) <= 5000 ? (int8_t)s.level() : NO_READING;
        s.histPos = (s.histPos + 1) % HISTORY;
      }
  }

  if (holding_ && !reached(now, holdUntil_)) return;
  holding_ = false;
  // Strongest first. Rows only trade places when clearly different, so near ties don't flicker.
  for (int k = 0; k < 2; k++)
    for (int i = 1; i < n_[k]; i++)
      for (int j = i; j > 0 && order_[k][j]->smooth > order_[k][j - 1]->smooth + 1.5f; j--) {
        Signal* t = order_[k][j]; order_[k][j] = order_[k][j - 1]; order_[k][j - 1] = t;
      }
}

}  // namespace snifr
