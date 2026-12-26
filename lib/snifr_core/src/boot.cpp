// The boot-up: checks, the hound sniffs, sneezes, and shows the logo. Follows design/snifr.py frame by frame.
#include <math.h>
#include <stdio.h>
#include "screens.h"

namespace snifr {

static const double SNIFF[3] = {3.0, 3.9, 4.8}, SNEEZE = 6.1, LAND = 6.9;
static const int NX = 21, NY = 16, LX = 4, LY = 5;

static uint32_t flicker(uint32_t i, uint32_t k) {
  uint32_t x = i * 2654435761u ^ k * 2654462209u;
  x ^= x >> 15; x *= 0x2c1b3c6du;
  return x ^ x >> 12;
}
static int near(double v) { return (int)nearbyint(v); }

static void checks(Canvas& c, double t, const BootInfo& b) {
  if (t < .25) { if ((int)(t * 8) % 2 == 0) c.put(0, 0, '_', BN.hi); return; }
  c.put(0, 0, "snifr 0.1", BN.hi);
  char batt[12];
  if (b.battery < 0) strcpy(batt, "not found"); else snprintf(batt, sizeof batt, "%d%%", b.battery);
  const struct { const char *a, *b; const Palette* p; bool ok; } L[6] = {
      {"screen", "240x320", nullptr, true}, {"memory", b.memory, nullptr, true}, {"Wi-Fi", "2.4 GHz", &WF, true},
      {"BT board", b.btText, &BT, b.btOk}, {"battery", batt, nullptr, b.battery >= 0}, {"nose", "wet", nullptr, true}};
  double u = (t - .45) / .27;
  for (int i = 0; i < 6; i++) {
    if (u < i) break;
    int n = (int)((u - i) * 60) + 4; if (n > 30) n = 30;
    char line[40];
    int len = snprintf(line, sizeof line, "%-9s%s ", L[i].a, L[i].b);
    while (len < 26) line[len++] = '.';
    line[len < n ? len : n] = 0;
    c.put(0, 2 + i, line, BN.mid);
    if (L[i].p) for (int k = 0; k < n && L[i].a[k]; k++) c.put(k, 2 + i, L[i].a[k], L[i].p->hi);
    if (u - i > .65) c.put(28, 2 + i, L[i].ok ? "ok" : "--", L[i].ok ? BN.hi : BN.mid);
  }
  int y = 2 + (int)u + 1; if (y < 2) y = 2; if (y > 8) y = 8;
  if ((int)(t * 4) % 2 == 0) c.put(0, y == 8 ? 9 : y, '_', BN.hi);
}

static void sniffing(Canvas& c, double t) {
  double up = fmin(1, (t - 2.5) / .3);
  bool sniff = false;
  for (double s : SNIFF) if (s <= t && t < s + .55) sniff = true;
  int i = -1;
  for (const Crumb& p : CRUMBS) {
    i++;
    if (p.j > up * 1.01 && up < 1) continue;
    double e = (t - (SNIFF[p.wave] + p.j * .3)) / .42;
    if (e >= 1) continue;
    const Palette& pp = p.x < 15 ? WF : BT;
    if (e > 0) {  // on its way to the nose
      e *= e;
      double cx = NX + 4, cy = p.y * .55 + NY * .45, f = 1 - e;
      c.put(near(f * f * p.x + 2 * e * f * cx + e * e * (NX + 1)), near(f * f * p.y + 2 * e * f * cy + e * e * NY), p.ch, pp.hi);
    } else {
      uint32_t r = flicker(i, (uint32_t)(t * 7.5));
      c.put(p.x, p.y, r % 100 < 12 ? BOOT_CHARS[(r >> 8) % (sizeof BOOT_CHARS - 1)] : p.ch, p.j > .45 ? pp.mid : pp.lo);
    }
  }
  bool hold = t > 5.5;
  drawDog(c, 0, t > 5.75 ? 12 : 13, BN.hi, hold ? '>' : 'o', sniff && (int)(t * 15) % 4 < 2 ? 'O' : '@');
  if (sniff) c.put(22, 18, "sniff", BN.mid);
  if (hold) c.put(24, 18, "ah..", BN.mid);
}

static void typed(Canvas& c, int x, int y, const char* s, int n, Color col) { for (int i = 0; i < n && s[i]; i++) c.put(x + i, y, s[i], col); }

static void sneeze(Canvas& c, double t, const BootInfo& b) {
  double k = fmin(1, fmax(0, (t - SNEEZE - .55) / .4));
  k = k * k * (3 - 2 * k);
  bool shut = t < SNEEZE + .4;
  if (t < LAND + .25)
    for (const Drop& d : DROPS) {
      double e = t - SNEEZE - d.wait;
      if (e <= 0) continue;
      const Palette& p = d.wifi ? WF : BT;
      c.put(near(NX + cos(d.a) * d.v * e), near(NY + sin(d.a) * d.v * .62 * e + 5 * e * e), d.ch, e < .35 ? p.hi : e < .6 ? p.mid : p.lo);
    }
  drawDog(c, near(LX * k), near(13 + (LY - 13) * k), BN.hi, shut ? '>' : t < LAND + .7 ? '^' : 'o');
  if (shut) c.put(22, 18, "CHOO!", BN.hi);
  if (t > LAND + .2) typed(c, 11, 14, "s n i f r", (int)((t - LAND - .2) / .07), BN.hi);
  if (t > LAND + .95) typed(c, 7, 16, "made by anonymous", (int)((t - LAND - .95) / .04), BN.mid);
  if (t > LAND + 1.7) {
    double u = fmin(1, (t - LAND - 1.7) / .5);
    char s[20];
    snprintf(s, sizeof s, "%d Wi-Fi", near(b.wifi * u)); c.put(8, 18, s, WF.hi);
    snprintf(s, sizeof s, "%2d BT", near(b.bt * u)); c.put(17, 18, s, BT.hi);
  }
}

void drawBoot(Canvas& c, double t, const BootInfo& b) {
  c.clear();
  if (t < 2.5) checks(c, t, b);
  else if (t < SNEEZE) sniffing(c, t);
  else sneeze(c, t, b);
}
}  // namespace snifr
