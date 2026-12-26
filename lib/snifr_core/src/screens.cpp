#include "screens.h"
#include <math.h>
#include <stdio.h>

namespace snifr {

static const char* DOG[] = {"    .-----.__", "  /####\\     `-.", " /######\\  o   `----.", " |######|          (@", " |######|   .______,'", "  \\####/   /", "   `--' |  |"};
static const char* CAMERA[] = {"   ______________", "  /__/__/__/__/_/", "         ||", "  .------||----.__", "  | .          |  \\", "  | :   ====   | ? |", "  '------..----'__/", "         ||", "         ||"};

static const Palette& pal(Radio r) { return r == Radio::Wifi ? WF : BT; }
static Tab tabOf(Radio r) { return r == Radio::Wifi ? Tab::Wifi : Tab::Bt; }

void shortName(const char* in, char out[16]) {
  int colons = 0;
  for (const char* p = in; *p; p++) colons += *p == ':';
  if (colons == 5 && strlen(in) == 17) snprintf(out, 16, "%.5s..%s", in, in + 12);
  else snprintf(out, 16, "%.15s", in);
}

void agoText(uint32_t ms, char* out, size_t cap) {
  unsigned s = ms / 1000;
  if (s < 2) snprintf(out, cap, "now");
  else if (s < 120) snprintf(out, cap, "%u s ago", s);
  else snprintf(out, cap, "%u min ago", s / 60);
}

static void battText(int b, char out[8]) { if (b < 0) strcpy(out, "--%"); else snprintf(out, 8, "%d%%", b > 100 ? 100 : b); }

static void bar(Canvas& c, int row, int rssi, Color col) {
  int n = (int)nearbyint((rssi + 92) / 50.0 * 8);
  n = n < 1 ? 1 : n > 8 ? 8 : n;
  for (int i = 0; i < n; i++) c.put(18 + i, row, '=', col);
}

void drawDog(Canvas& c, int x, int y, Color col, char eye, char nose) {
  for (int r = 0; r < 7; r++)
    for (int i = 0; DOG[r][i]; i++) {
      char ch = DOG[r][i];
      if (ch == ' ') continue;
      c.put(x + i, y + r, ch == 'o' ? eye : ch, col);
    }
  c.put(x + 20, y + 3, nose, col);
}

void drawHeader(Canvas& c, Tab on, int battery) {
  static const struct { const char* t; const Palette* p; int x; } T[] = {{"both", &BN, 0}, {"Wi-Fi", &WF, 5}, {"BT", &BT, 11}, {"radar", &GR, 14}, {"flock", &BN, 20}};
  for (int i = 0; i < 5; i++) {
    bool sel = i == (int)on;
    c.put(T[i].x, 0, T[i].t, sel ? T[i].p->hi : T[i].p->mid);
    if (sel) for (int k = 0; T[i].t[k]; k++) c.put(T[i].x + k, 1, '-', T[i].p->hi);
  }
  char b[8]; battText(battery, b);
  c.right(0, b, BN.mid);
}

static void drawRow(Canvas& c, int y, const Row& r, const Palette& p, bool sel) {
  Color col = sel ? p.hi : p.mid;
  char t[16];
  if (sel) c.put(0, y, '>', col);
  shortName(r.name, t); c.put(2, y, t, col);
  bar(c, y, r.rssi, col);
  snprintf(t, sizeof t, "%d", r.rssi); c.right(y, t, col);
  if (r.bang) c.put(1, y, '!', RD.hi);
}

void drawList(Canvas& c, Radio r, int battery, int total, const Row* rows, int n, int sel) {
  char t[16];
  c.clear(); drawHeader(c, tabOf(r), battery);
  snprintf(t, sizeof t, "%d heard", total); c.right(1, t, pal(r).mid);
  for (int i = 0; i < n && i < 7; i++) {
    drawRow(c, 3 + 2 * i, rows[i], pal(r), i == sel);
    c.put(2, 4 + 2 * i, rows[i].note, rows[i].noteRed ? RD.mid : pal(r).mid);
  }
}

void drawBoth(Canvas& c, int battery, int wt, const Row* w, int nw, int bt, const Row* b, int nb, int sel, bool lost, int reveal) {
  c.clear(); drawHeader(c, Tab::Both, battery);
  char t[20]; int r = 0;
  if (reveal <= 0) return;
  snprintf(t, sizeof t, "Wi-Fi %d", wt); c.put(2, 3, t, WF.mid);
  if (!nw) c.put(2, 4, "Still sniffing.", WF.mid);
  for (int i = 0; i < nw && r < reveal; i++, r++) drawRow(c, 4 + i, w[i], WF, r == sel);
  if (r >= reveal) return;
  if (lost) { c.put(2, 11, "Bluetooth --", BT.mid); c.put(2, 12, "Can't hear the BT board", BT.mid); return; }
  snprintf(t, sizeof t, "Bluetooth %d", bt); c.put(2, 11, t, BT.mid);
  if (!nb) c.put(2, 12, "Still sniffing.", BT.mid);
  for (int i = 0; i < nb && r < reveal; i++, r++) drawRow(c, 12 + i, b[i], BT, r == sel);
}

void drawHints(Canvas& c, const char* tt, const char* th, const char* bt, const char* bh) {
  const char* v[2][3] = {{"top", tt, th}, {"bottom", bt, bh}};
  for (int i = 0; i < 2; i++) {
    c.put(0, 18 + i, v[i][0], BN.mid);
    if (v[i][1]) c.put(8, 18 + i, v[i][1], BN.mid);
    if (v[i][2]) { c.put(16, 18 + i, "hold: ", BN.mid); c.put(22, 18 + i, v[i][2], BN.mid); }
  }
}

void drawWarning(Canvas& c, const char* what, const char* detail) {
  for (int y = 18; y < 20; y++) for (int x = 0; x < 26; x++) c.put(x, y, ' ', BLACK);
  c.put(0, 18, '!', RD.hi); c.put(2, 18, what, RD.hi); c.put(2, 19, detail, RD.mid);
}

static void scent(Canvas& c, int y, const Palette& p) {
  c.put(24, y + 3, ". .", p.mid); c.put(26, y + 2, '.', p.lo); c.put(28, y + 1, '.', p.lo); c.put(28, y + 4, '.', p.lo);
}

void drawEmpty(Canvas& c, Radio r, int battery) {
  const Palette& p = pal(r);
  c.clear(); drawHeader(c, tabOf(r), battery); drawDog(c, 2, 4, p.hi); scent(c, 4, p);
  c.put(2, 13, r == Radio::Wifi ? "No Wi-Fi yet" : "No Bluetooth yet", p.hi);
  c.put(2, 14, "Still sniffing.", p.mid);
}

void drawLost(Canvas& c, int battery) {
  c.clear(); drawHeader(c, Tab::Bt, battery); drawDog(c, 2, 4, BT.hi, 'x');
  c.put(2, 13, "Can't hear the BT board", BT.hi); c.put(2, 14, "Check its two wires.", BT.mid); c.put(2, 16, "Wi-Fi still works.", WF.mid);
}

void drawNoMotionChip(Canvas& c, int battery) {
  c.clear(); drawHeader(c, Tab::Radar, battery); drawDog(c, 2, 4, GR.hi, 'x');
  c.put(2, 13, "No motion chip found", GR.hi); c.put(2, 14, "The radar needs one.", GR.mid);
}

void drawLowBattery(Canvas& c, int percent) {
  c.clear(); drawDog(c, 2, 4, BN.hi, '-');
  c.put(24, 5, 'z', BN.lo); c.put(26, 4, 'z', BN.mid); c.put(28, 3, 'Z', BN.hi);
  char t[24]; snprintf(t, sizeof t, "Battery %d%%", percent);
  c.put(2, 13, t, BN.hi); c.put(2, 14, "Plug in USB-C.", BN.mid);
}

void drawIdle(Canvas& c, bool alert, int wifi, int bt, int battery) {
  char t[20];
  c.clear(); drawDog(c, 4, 5, alert ? RD.hi : BN.hi, alert ? 'O' : 'o');
  snprintf(t, sizeof t, "%d Wi-Fi", wifi); c.put(8, 14, t, WF.hi);
  snprintf(t, sizeof t, "%d BT", bt); c.put(17, 14, t, BT.hi);
  battText(battery, t); c.right(19, t, BN.mid);
}

void drawDetail(Canvas& c, int battery, const Detail& d) {
  const Palette& p = pal(d.radio);
  bool paused = d.pausedFor >= 0;
  Color main = paused ? p.mid : p.hi;
  char t[24];
  c.clear(); drawHeader(c, d.tab, battery);
  c.put(0, 3, d.name, main); c.put(0, 4, d.info, p.mid);
  int f = d.flag[0] ? 1 : 0;
  if (f) c.put(0, 5, d.flag, d.flagRed ? RD.hi : BN.mid);
  c.put(10, 8 + f, "dBm", p.mid);
  c.put(15, 6 + f, paused ? "paused" : d.trend, paused ? BN.hi : main);
  if (paused) { snprintf(t, sizeof t, "%d s ago", d.pausedFor); c.put(15, 7 + f, t, BN.mid); }
  for (int x = 0; x < HISTORY; x++) {
    if (d.hist[x] == NO_READING) continue;
    int n = (int)nearbyint((d.hist[x] + 74) / 34.0 * 15);
    n = n < 0 ? 0 : n > 14 ? 14 : n;
    c.put(x, 15 - n / 3, "_-'"[n % 3], x >= 25 ? main : p.mid);
  }
  c.put(0, 17, "30 s ago", p.mid); c.right(17, "now", p.mid);
  c.put(0, 18, d.foot1, BN.hi); c.put(0, 19, d.foot2, d.foot2Bright ? BN.hi : BN.mid);
  snprintf(t, sizeof t, "%d", d.rssi < -99 ? -99 : d.rssi); c.big(0, 6 + f, t, 3, main);
}

static void drawCamera(Canvas& c, int row, int lines, Color col, bool plainLens) {
  for (int i = 0; i < lines; i++)
    for (int k = 0; CAMERA[i][k]; k++) {
      char ch = CAMERA[i][k];
      if (ch != ' ') c.put(5 + k, row + i, plainLens && ch == '?' ? 'o' : ch, col);
    }
}

void drawFlock(Canvas& c, const FlockPage& g) {
  char t[32];
  c.clear(); drawHeader(c, Tab::Flock, g.battery);
  snprintf(t, sizeof t, "listening on ch %d", g.channel); c.put(0, 3, t, BN.mid);
  snprintf(t, sizeof t, "%d heard", g.totalHeard); c.right(3, t, BN.mid);
  bool split = g.nReported > 0, strong = false;
  int n = g.nHeard, max = split ? FLOCK_ROWS_SPLIT : FLOCK_ROWS;
  for (int i = 0; i < n && i < max; i++) {
    const FlockRow& r = g.heard[i]; const Palette& p = pal(r.radio);
    int y = 5 + 3 * i; bool s = i == g.selHeard, bang = r.strong && !r.quiet;
    Color col = r.quiet ? BN.mid : s ? p.hi : p.mid;
    if (s) c.put(0, y, '>', r.quiet ? BN.hi : col);
    if (bang) c.put(1, y, '!', RD.hi);
    char nm[16]; shortName(r.name, nm); c.put(2, y, nm, col);
    if (r.quiet) c.right(y, "--", col);
    else { bar(c, y, r.rssi, col); snprintf(t, sizeof t, "%d", r.rssi); c.right(y, t, col); }
    if (r.quiet) snprintf(t, sizeof t, "quiet for %u min", (unsigned)(r.ago / 60000));
    else { char a[16]; agoText(r.ago, a, sizeof a); snprintf(t, sizeof t, "%s match, %s", r.strong ? "strong" : "weak", a); }
    c.put(2, y + 1, t, bang ? RD.mid : r.quiet ? BN.mid : p.mid);
    strong = strong || r.strong;
  }
  if (split) {
    if (!n) { c.put(2, 5, "None heard yet", BN.hi); c.put(2, 6, "Cameras can be silent.", BN.mid); }
    c.put(0, 11, g.where, BN.mid);
    snprintf(t, sizeof t, "%d reported", g.totalReported); c.right(11, t, BN.mid);
    for (int i = 0; i < g.nReported && i < REPORT_ROWS; i++) {
      Color col = i == g.selReported ? BN.hi : BN.mid;
      int y = 13 + i;
      if (i == g.selReported) c.put(0, y, '>', col);
      c.put(2, y, g.reported[i].brand, col); c.right(y, g.reported[i].distance, col, 27); c.put(28, y, g.reported[i].way, col);
    }
    c.put(0, 19, g.foot, BN.mid);
  } else if (!n) {
    drawDog(c, 2, 5, BN.hi); scent(c, 5, BN);
    c.put(2, 13, "None heard yet", BN.hi); c.put(2, 14, "Cameras can be silent.", BN.mid);
    c.put(2, 16, g.note1, BN.hi); c.put(2, 17, g.note2, BN.mid);
  } else {
    if (g.totalHeard == 1) {
      bool q = g.heard[0].quiet, red = !q && g.heard[0].strong;
      drawCamera(c, 8, 9, red ? RD.hi : BN.lo, false);
      c.mid(18, q ? "it may still be there" : red ? "possible Flock camera" : "weak match only", red ? RD.hi : BN.mid);
    } else {
      c.mid(18, "possible Flock cameras", strong ? RD.mid : BN.mid);
    }
    snprintf(t, sizeof t, "%s", g.note1);
    if (t[0] >= 'A' && t[0] <= 'Z') t[0] += 32;
    c.mid(19, t, BN.mid);
  }
}

void drawReported(Canvas& c, int battery, const Reported& r) {
  char t[31];
  c.clear(); drawHeader(c, Tab::Flock, battery);
  c.put(0, 3, r.title, BN.hi); c.put(0, 4, "reported, so it may be gone", BN.mid);
  c.put(10, 8, r.unit, BN.mid);
  snprintf(t, sizeof t, "%s of you", r.way); c.put(15, 6, t, BN.hi);
  c.put(15, 7, r.line2, BN.mid);
  if (r.faces[0]) { snprintf(t, sizeof t, "it faces %s", r.faces); c.put(15, 8, t, BN.mid); }
  drawCamera(c, 9, 7, BN.mid, true);
  snprintf(t, sizeof t, "list from %s", r.listDate); c.put(0, 17, t, BN.mid);
  c.put(0, 18, "(c) OpenStreetMap", BN.mid); c.put(0, 19, "contributors, ODbL", BN.mid);
  c.big(0, 6, r.number, 3, BN.hi);
}

}  // namespace snifr
