// A 240 x 320 picture in memory that text and dots are drawn into before it goes to the screen.
#pragma once
#include <stdint.h>
#include "tables.h"

namespace snifr {

constexpr int SCREEN_W = 240, SCREEN_H = 320, COLS = 30, ROWS = 20;

typedef uint16_t Color;  // RGB565
constexpr Color rgb(uint32_t h) { return (Color)((h >> 19 & 31) << 11 | (h >> 10 & 63) << 5 | (h >> 3 & 31)); }

struct Palette { Color hi, mid, lo; };
constexpr Color BLACK = 0;
constexpr Palette WF{rgb(0xFF9A2E), rgb(0xC4701C), rgb(0x6B3A0E)};  // orange: Wi-Fi
constexpr Palette BT{rgb(0x5BB4FF), rgb(0x3585C8), rgb(0x1A4A78)};  // blue: Bluetooth
constexpr Palette BN{rgb(0xF2EFE6), rgb(0xA09C92), rgb(0x4E4C46)};  // bone: Snifr itself
constexpr Palette GR{rgb(0x6CFF7A), rgb(0x2FA84A), rgb(0x124A22)};  // green: the radar only
constexpr Palette RD{rgb(0xFF4B44), rgb(0xE0514A), rgb(0x5E1A17)};  // red: warnings only

class Canvas {
 public:
  explicit Canvas(uint16_t* px) : px_(px) {}
  void clear();
  void dot(int x, int y, Color c) { if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H) px_[y * SCREEN_W + x] = c; }
  Color at(int x, int y) const { return px_[y * SCREEN_W + x]; }
  void put(int col, int row, char ch, Color c);
  void put(int col, int row, const char* s, Color c, bool skipSpaces = false);
  void right(int row, const char* s, Color c, int endCol = COLS);
  void mid(int row, const char* s, Color c);
  void big(int col, int row, const char* s, int scale, Color c);
  void glyph(int cx, int cy, char ch, Color c);  // centred on a pixel, no background
  uint16_t* pixels() { return px_; }

 private:
  uint16_t* px_;
};

}  // namespace snifr
