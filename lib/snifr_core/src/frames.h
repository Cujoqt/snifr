// Looks at one received Wi-Fi management frame and says whether it matters. Nothing from the frame is kept.
#pragma once
#include "types.h"
namespace snifr {
enum class FrameKind : uint8_t { Other, KickOff, Flock };  // KickOff = deauth or disassoc
struct FrameInfo { FrameKind kind = FrameKind::Other; Addr addr{}; Clue clue = Clue::None; };
FrameInfo inspectFrame(const uint8_t* f, size_t n);        // n without the 4 checksum bytes at the end
Clue clueForNetwork(const Addr& a, const char* name);      // for networks found by the normal scan
}  // namespace snifr
