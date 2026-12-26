#include "canvas.h"
#include <string.h>
namespace snifr {

static const uint8_t* bits(char ch) { return FONT8X16[ch >= 32 && ch < 127 ? ch - 32 : '?' - 32]; }

void Canvas::clear() { memset(px_, 0, SCREEN_W * SCREEN_H * 2); }

void Canvas::put(int col, int row, char ch, Color c) {
  if (col < 0 || col >= COLS || row < 0 || row >= ROWS) return;
  const uint8_t* f = bits(ch);
  for (int y = 0; y < 16; y++) {
    uint16_t* p = px_ + (row * 16 + y) * SCREEN_W + col * 8;
    for (int x = 0; x < 8; x++) p[x] = f[y] >> (7 - x) & 1 ? c : BLACK;
  }
}
void Canvas::put(int col, int row, const char* s, Color c, bool skip) {
  for (; *s; s++, col++) if (!(skip && *s == ' ')) put(col, row, *s, c);
}
void Canvas::right(int row, const char* s, Color c, int end) { put(end - (int)strlen(s), row, s, c); }
void Canvas::mid(int row, const char* s, Color c) { put((COLS - (int)strlen(s)) / 2, row, s, c); }
void Canvas::big(int col, int row, const char* s, int z, Color c) {
  for (int i = 0; s[i]; i++)
    for (int y = 0; y < 16 * z; y++)
      for (int x = 0; x < 8 * z; x++)
        if (bits(s[i])[y / z] >> (7 - x / z) & 1) dot(col * 8 + i * 8 * z + x, row * 16 + y, c);
}
void Canvas::glyph(int cx, int cy, char ch, Color c) {
  for (int y = 0; y < 16; y++) for (int x = 0; x < 8; x++) if (bits(ch)[y] >> (7 - x) & 1) dot(cx - 4 + x, cy - 8 + y, c);
}
}  // namespace snifr
