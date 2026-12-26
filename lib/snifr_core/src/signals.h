// The one shared list of everything Snifr hears. The screen only ever draws from here.
#pragma once
#include "types.h"

namespace snifr {

constexpr int LIST_MAX = 64;       // per radio
constexpr int HISTORY = 30;        // seconds of strength kept for the graph
constexpr int8_t NO_READING = -128;
constexpr uint32_t ROW_TIMEOUT_MS = 30000;
constexpr uint32_t FLOCK_TIMEOUT_MS = 60000;
constexpr uint32_t HOLD_ORDER_MS = 3000;

struct Signal : Sighting {
  uint32_t id = 0;         // stays the same while the row lives
  uint32_t lastHeard = 0;
  float smooth = 0;
  int8_t raw = 0;          // newest reading, not evened out
  int8_t hist[HISTORY];
  uint8_t histPos = 0;
  int level() const;       // evened-out strength in dBm
  int8_t history(int i) const { return hist[(histPos + i) % HISTORY]; }  // 0 = oldest, 29 = now
};

class SignalList {
 public:
  void hear(const Sighting& s, uint32_t now);
  void tick(uint32_t now);                    // drop old rows, keep the graph going, re-sort
  void hold(uint32_t now) { holdUntil_ = now + HOLD_ORDER_MS; holding_ = true; }
  void keepFlock(bool keep) { keepFlock_ = keep; }  // while the Flock view is open
  void keepAll(bool keep) { keepAll_ = keep; }      // while you turn for the radar
  int count(Radio r) const { return n_[(int)r]; }
  const Signal* at(Radio r, int i) const { return i >= 0 && i < n_[(int)r] ? order_[(int)r][i] : nullptr; }
  const Signal* find(Radio r, const Addr& a) const;
  const Signal* byId(uint32_t id) const;
  uint16_t channelsInUse() const;             // bit n = channel n

 private:
  Signal slot_[2][LIST_MAX];
  bool used_[2][LIST_MAX] = {};
  Signal* order_[2][LIST_MAX] = {};
  int n_[2] = {0, 0};
  uint32_t nextId_ = 1, holdUntil_ = 0, lastSecond_ = 0;
  bool holding_ = false, keepFlock_ = false, keepAll_ = false, started_ = false;
  void removeAt(int r, int i);
};

}  // namespace snifr
