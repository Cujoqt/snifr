// Shared types. Everything in this folder is plain C++ with no board code, so it can be tested on a computer.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace snifr {

struct Addr {
  uint8_t b[6];
  bool operator==(const Addr& o) const { return memcmp(b, o.b, 6) == 0; }
  bool operator!=(const Addr& o) const { return !(*this == o); }
};

enum class Radio : uint8_t { Wifi, Ble };

// What a tracker tag says about itself. Separated = its owner is not nearby.
enum class Tracker : uint8_t { None, OwnerNear, Separated };

// Which clue made something look like a Flock camera.
enum class Clue : uint8_t {
  None,
  WifiProbe,    // searches for Wi-Fi exactly like one
  WifiAddress,  // address registered to Flock Safety
  WifiName,     // weak: a "Flock-xxxxxx" network, which anyone can name
  BleName,
  BleService,
  BleSerial,
  BleMaker,     // weak: a maker ID that other products share
};
inline bool isStrong(Clue c) { return c != Clue::None && c != Clue::WifiName && c != Clue::BleMaker; }

constexpr size_t NAME_MAX_LEN = 32;

// One thing heard, once.
struct Sighting {
  Radio radio = Radio::Wifi;
  Addr addr{};
  char name[NAME_MAX_LEN + 1] = {};
  int8_t rssi = -100;
  uint8_t channel = 0;
  bool locked = false;
  bool network = false;  // a real Wi-Fi network, not just a device that was overheard
  Tracker tracker = Tracker::None;
  Clue clue = Clue::None;
};

// Time differences stay right when the millisecond clock wraps after 49 days.
inline uint32_t since(uint32_t now, uint32_t then) { return now - then; }
inline bool reached(uint32_t now, uint32_t when) { return (int32_t)(now - when) >= 0; }

// Copies a name as plain ASCII: each other character becomes one '?'.
void plainName(const char* in, size_t len, char* out, size_t cap);

}  // namespace snifr
