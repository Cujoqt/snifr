// Reads one Bluetooth advert: its name, whether it is a tracker tag, and any Flock clue.
#pragma once
#include "types.h"
namespace snifr {
struct AdvInfo { char name[NAME_MAX_LEN + 1] = {}; Tracker tracker = Tracker::None; Clue clue = Clue::None; };
AdvInfo parseAdv(const uint8_t* p, size_t n);
}  // namespace snifr
