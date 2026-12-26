// Tells a tap from a hold and ignores contact bounce.
#pragma once
#include <stdint.h>
namespace snifr {
enum class Press : uint8_t { None, Tap, Hold };
class Button {
 public:
  explicit Button(uint32_t holdMs) : holdMs_(holdMs) {}
  Press update(bool down, uint32_t now) {
    if (down != last_) { last_ = down; changed_ = now; }
    if (now - changed_ < 25) return Press::None;
    if (down == stable_) {
      if (stable_ && armed_ && !held_ && now - since_ >= holdMs_) { held_ = true; return Press::Hold; }
      return Press::None;
    }
    stable_ = down;
    if (down) { since_ = now; held_ = false; return Press::None; }
    bool tap = armed_ && !held_;
    armed_ = true;  // a button already down at power-on counts only after it is let go
    return tap ? Press::Tap : Press::None;
  }
  bool isDown() const { return stable_; }
 private:
  uint32_t holdMs_, changed_ = 0, since_ = 0;
  bool last_ = true, stable_ = true, held_ = false, armed_ = false;
};
}  // namespace snifr
