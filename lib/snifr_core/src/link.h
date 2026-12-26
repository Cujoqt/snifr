// The wire between the two boards: one short text line per message, with a checksum.
//   D <address> <strength> <tracker> <clue> <name>*<checksum>
//   H*<checksum>          "still here", once a second
#pragma once
#include "types.h"
namespace snifr {
constexpr size_t LINK_LINE = 72;
constexpr uint32_t LINK_BAUD = 230400;
constexpr uint32_t LINK_LOST_MS = 5000;
int encodeDevice(const Sighting& s, char* out, size_t cap);
int encodeHeartbeat(char* out, size_t cap);
enum class LinkMsg : uint8_t { None, Device, Heartbeat };
class LinkReader {
 public:
  LinkMsg feed(char c);
  const Sighting& device() const { return dev_; }
 private:
  char buf_[LINK_LINE];
  size_t n_ = 0;
  bool skip_ = false;
  Sighting dev_;
  LinkMsg parse();
};
}  // namespace snifr
