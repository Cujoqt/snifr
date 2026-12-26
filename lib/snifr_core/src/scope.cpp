// The round radar screen, drawn pixel by pixel. Follows design/scope.py.
#include <math.h>
#include <stdio.h>
#include "screens.h"

namespace snifr {

static const int SX = 120, SY = 146, R = 108;
static const float TRAIL = 100, RAD = (float)(M_PI / 180);

struct Mix { float r, g, b; };
static Mix open(Color c) { int r = c >> 11, g = c >> 5 & 63, b = c & 31; return {(float)(r << 3 | r >> 2), (float)(g << 2 | g >> 4), (float)(b << 3 | b >> 2)}; }
static Color mix(Mix a, Mix b, float t) {
  int r = (int)nearbyintf(a.r + (b.r - a.r) * t), g = (int)nearbyintf(a.g + (b.g - a.g) * t), l = (int)nearbyintf(a.b + (b.b - a.b) * t);
  return rgb((uint32_t)(r << 16 | g << 8 | l));
}
static int near(float v) { return (int)nearbyintf(v); }

// Distance and bearing for one quarter of the circle, worked out once; the other quarters mirror it.
// Top 13 bits: 0 to 90 degrees. Low 3 bits: 0 outside, 1 inside, 2 ring, 3 rim, 4 just past the rim.
static uint16_t quarter[R + 1][R + 1];
static const float STEP = 90.f / 8191;
static Color ramp[16], rampLine[16];
static void prepare() {
  static bool done = false;
  if (done) return;
  done = true;
  for (int y = 0; y <= R; y++)
    for (int x = 0; x <= R; x++) {
      float r = sqrtf((float)(x * x + y * y));
      int angle = (int)lroundf(atan2f((float)x, (float)y) / RAD / STEP);  // 0 = up, 90 = right
      int kind = r > R + .5f ? 0 : fabsf(r - R) < .5f ? 3 : (fabsf(r - R * 2 / 3.f) < .5f || fabsf(r - R / 3.f) < .5f) ? 2 : r < R ? 1 : 4;
      quarter[y][x] = (uint16_t)(angle << 3 | kind);
    }
  for (int i = 0; i < 16; i++) {
    ramp[i] = mix({0, 0, 0}, {18, 96, 40}, powf(i / 15.f, 1.6f));
    rampLine[i] = mix(open(ramp[i]), open(GR.mid), .45f);
  }
}
static float bearing(int dx, int dy) {  // dy down
  float a = (quarter[dy < 0 ? -dy : dy][dx < 0 ? -dx : dx] >> 3) * STEP;
  if (dy <= 0) return dx >= 0 ? a : a > 0 ? 360 - a : 0;
  return dx >= 0 ? 180 - a : 180 + a;
}
static float wrap(float a) { a = fmodf(a, 360); return a < 0 ? a + 360 : a; }

static void blob(Canvas& c, int x, int y, int r, Color col) {
  for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (i * i + j * j <= r * r + 1) c.dot(x + i, y + j, col);
}
static void corners(Canvas& c, int x, int y, int d, Color col) {
  for (int sx = -1; sx < 2; sx += 2) for (int sy = -1; sy < 2; sy += 2)
    for (int k = 0; k < 4; k++) { c.dot(x + sx * (d - k), y + sy * d, col); c.dot(x + sx * d, y + sy * (d - k), col); }
}
static float reach(int rssi) { float r = 20 + (-42 - rssi) / 46.f * 82; return r < 14 ? 14 : r > 102 ? 102 : r; }
static float sum(Color c) { Mix m = open(c); return m.r + m.g + m.b; }

void drawRadar(Canvas& c, const RadarView& v) {
  prepare();
  c.clear(); drawHeader(c, Tab::Radar, v.battery);
  bool left = v.turning && v.arm < 0;               // turning to the left draws the mirror image
  float turned = fabsf(v.arm), hd = wrap(v.arm);
  bool anyUnknown = false;
  for (int i = 0; i < v.n; i++) anyUnknown = anyUnknown || !v.blips[i].known;

  if (v.turning) {
    c.put(2, 18, "Turn on the spot, slowly", BN.hi); c.put(2, 19, "Hold Snifr to your chest", BN.mid);
  } else {
    if (v.sel >= 0 && v.sel < v.n) {
      const Palette& p = v.blips[v.sel].radio == Radio::Wifi ? WF : BT;
      char t[8]; snprintf(t, sizeof t, "%d", v.blips[v.sel].rssi);
      c.put(0, 18, '>', p.hi); c.put(2, 18, v.name, p.hi); c.put(25, 18, "     ", p.hi); c.right(18, t, p.hi); c.put(2, 19, v.note, p.mid);
    } else {
      c.put(2, 18, "Nothing heard this turn", BN.hi); c.put(2, 19, "Hold the top button", BN.mid);
    }
    if (anyUnknown) c.put(2, 16, "side unknown", BN.mid);
  }

  float dimLine = sum(GR.lo);
  for (int dy = -R; dy <= R; dy++)
    for (int dx = -R; dx <= R; dx++) {
      int kind = quarter[dy < 0 ? -dy : dy][dx < 0 ? -dx : dx] & 7;
      if (!kind) continue;
      float b = bearing(dx, dy), ago = left ? wrap(b - hd) : wrap(hd - b);
      int glow = -1;
      if (ago < TRAIL && (kind == 1 || kind == 2) && !(v.turning && ago > turned)) glow = (int)((1 - ago / TRAIL) * 15.99f);
      bool line = kind >= 2 || !dx || !dy;
      if (kind == 4) line = !dx || !dy;
      Color col;
      if (v.turning && kind == 3) col = (left ? wrap(360 - b) : b) < turned ? GR.hi : GR.lo;
      else if (line) col = kind == 3 ? GR.mid : glow >= 0 && sum(ramp[glow]) > dimLine ? rampLine[glow] : GR.lo;
      else if (glow >= 0) col = ramp[glow];
      else continue;
      c.dot(SX + dx, SY + dy, col);
    }
  for (int k = 0; k < 360; k += 30) {
    float s = sinf(k * RAD), co = cosf(k * RAD);
    for (int r = k % 90 ? R - 5 : R - 8; r < R; r++) c.dot(near(SX + s * r), near(SY - co * r), GR.mid);
  }
  float s = sinf(hd * RAD), co = cosf(hd * RAD);
  for (int i = 0; i < R * 2; i++) {
    float r = i / 2.f;
    for (int k = 0; k < 2; k++) c.dot(near(SX + s * r + co * .8f * k), near(SY - co * r + s * .8f * k), GR.hi);
  }

  if (!v.turning && v.sel >= 0 && v.sel < v.n && v.blips[v.sel].known) {  // a wide arc, because the side is only rough
    const Blip& b = v.blips[v.sel];
    float ra = reach(b.rssi);
    for (int k = -350; k <= 350; k += 5) { float w = (b.angle + k / 10.f) * RAD; c.dot(near(SX + sinf(w) * ra), near(SY - cosf(w) * ra), (b.radio == Radio::Wifi ? WF : BT).mid); }
  }

  int unknown = 0, selUnknown = 0;
  for (int i = 0; i < v.n; i++) if (!v.blips[i].known) { if (i == v.sel) selUnknown = unknown; unknown++; }
  int skip = selUnknown > 5 ? selUnknown - 5 : 0, at = 0;
  for (int i = 0; i < v.n; i++) {
    const Blip& b = v.blips[i];
    const Palette& p = b.radio == Radio::Wifi ? WF : BT;
    if (!b.known) {
      if (v.turning) continue;
      int k = at++ - skip;
      if (k < 0 || k > 5) continue;
      int x = 126 + 20 * k;
      blob(c, x, 265, 2, i == v.sel ? p.hi : p.mid);
      if (i == v.sel) corners(c, x, 265, 7, p.hi);
      continue;
    }
    if (v.turning && turned < (left ? wrap(360 - b.angle) : b.angle)) continue;
    float ago = left ? wrap(b.angle - hd) : wrap(hd - b.angle);
    float ra = reach(b.rssi);
    int x = near(SX + sinf(b.angle * RAD) * ra), y = near(SY - cosf(b.angle * RAD) * ra);
    float f = fmaxf(0, 1 - ago / 300);
    Color col = ago < 12 ? mix(open(p.hi), {255, 255, 255}, .5f) : mix(open(p.lo), open(p.hi), powf(f, .8f));
    blob(c, x, y, ago < 25 ? 3 : 2, col);
    if (i == v.sel && !v.turning) corners(c, x, y, 8, p.hi);
  }
  blob(c, SX, SY, 8, BLACK);
  c.glyph(SX, SY, '@', BN.hi);
}
}  // namespace snifr
