// The Wi-Fi radio, used only to receive: it takes turns between listing networks and listening on one channel.
// Snifr never joins a network and never sends a Wi-Fi frame.
#pragma once
#include "app.h"

class WifiEars {
 public:
  void begin();
  void step(snifr::App& app, uint32_t now);  // call often; never waits

 private:
  enum class Doing : uint8_t { Nothing, Scanning, Listening } doing_ = Doing::Nothing;
  snifr::Planner planner_;
  snifr::RadioJob job_{};
  uint32_t startedAt_ = 0;
  snifr::RadioMode mode_ = snifr::RadioMode::Normal;
  void start(snifr::App& app, uint32_t now);
  void takeNetworks(snifr::App& app, uint32_t now);
  void takeOverheard(snifr::App& app, uint32_t now);
};
