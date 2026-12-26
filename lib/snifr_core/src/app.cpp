#include "app.h"
#include <math.h>
#include <stdio.h>

namespace snifr {

static void addrText(const Addr& a, char* out, size_t cap) { snprintf(out, cap, "%02x:%02x:%02x:%02x:%02x:%02x", a.b[0], a.b[1], a.b[2], a.b[3], a.b[4], a.b[5]); }

void App::begin(uint32_t now, const char* memory) {
  booting_ = true; bootAt_ = lastPress_ = helpUntil_ = revealUntil_ = now; memory_ = memory;
}

bool App::linkLost(uint32_t now) const { return linkEver_ ? since(now, linkAt_) > LINK_LOST_MS : since(now, bootAt_) > LINK_LOST_MS; }

bool App::isAttacked(const Addr& a, uint32_t now) const {
  for (auto& m : attacked_) if (m.used && m.addr == a && since(now, m.at) < ATTACK_MARK_MS) return true;
  return false;
}

// ---- things heard ----

void App::hear(Sighting s, uint32_t now, uint32_t heardAt) {
  if (s.network && s.clue == Clue::None) s.clue = clueForNetwork(s.addr, s.name);
  list_.hear(s, now);

  if (s.tracker == Tracker::Separated && !mine_.has(s.addr)) watch_.heard(s.addr, now);
  else if (s.tracker == Tracker::OwnerNear) watch_.forget(s.addr);

  // In the Flock view a match is already on screen, so it counts as warned.
  if (isStrong(s.clue) && flockQuiet_.allow(s.addr, now) && view_ != Tab::Flock) {
    char t[25];
    snprintf(t, sizeof t, "heard on %s, %d", s.radio == Radio::Wifi ? "Wi-Fi" : "Bluetooth", s.rssi);
    warn(Warn::Flock, t);
  }

  if (turn_ == Turn::Turning) {
    int i = 0;
    while (i < heardN_ && !(heard_[i].radio == s.radio && heard_[i].addr == s.addr)) i++;
    if (i == heardN_) {
      if (heardN_ == 2 * LIST_MAX) return;
      heard_[heardN_++] = {s.radio, s.addr, Direction()};
    }
    heard_[i].dir.add(headingAt(heardAt), s.rssi);  // the raw reading, not evened out
  }
}

void App::attack(const Addr& router, uint32_t now) {
  int slot = 0;
  for (int i = 0; i < 8; i++) {
    if (attacked_[i].used && attacked_[i].addr == router) { slot = i; break; }
    if (attacked_[slot].used && (!attacked_[i].used || since(now, attacked_[i].at) > since(now, attacked_[slot].at))) slot = i;
  }
  attacked_[slot] = {router, now, true};
  if (!attackQuiet_.allow(router, now)) return;
  char name[NAME_MAX_LEN + 1], s[16], t[25];
  if (const Signal* g = list_.find(Radio::Wifi, router)) label(*g, false, name, sizeof name);
  else addrText(router, name, sizeof name);
  shortName(name, s);
  snprintf(t, sizeof t, "on %s", s);
  warn(Warn::Attack, t);
}

void App::warn(Warn k, const char* detail) {
  if (queued_ == 4) return;
  for (int i = 0; i < queued_; i++) if (queue_[i].kind == k && !strcmp(queue_[i].detail, detail)) return;
  queue_[queued_].kind = k;
  snprintf(queue_[queued_].detail, sizeof queue_[0].detail, "%s", detail);
  queued_++;
}

// Warnings wait for the boot-up to end, and for the Flock view to close.
bool App::warningShown() const { return queued_ > 0 && !booting_ && view_ != Tab::Flock; }

// ---- motion and the radar turn ----

void App::motion(const float a[3], const float g[3], uint32_t now) {
  meter_.update(a, g, now);
  if (turn_ != Turn::Turning) return;
  track_[trackN_ % TRACK] = {now, meter_.heading()};
  if (!trackN_ || since(now, track_[(trackN_ - 1) % TRACK].at) >= 50) trackN_++;
  if (fabsf(meter_.heading()) >= 360) finishTurn(now);
}

float App::headingAt(uint32_t t) const {
  for (int i = trackN_ - 1; i >= 0 && i > trackN_ - TRACK; i--) if (reached(t, track_[i % TRACK].at)) return track_[i % TRACK].heading;
  return trackN_ ? track_[trackN_ > TRACK ? (trackN_ + 1) % TRACK : 0].heading : 0;
}

void App::startTurn() {
  if (!motion_) return;
  turn_ = Turn::Turning; heardN_ = trackN_ = blipN_ = 0;
  meter_.start();
  list_.keepAll(true);
}

void App::collectBlips(bool final) {
  blipN_ = 0;
  for (int k = 0; k < 2; k++) {
    int taken = 0;
    for (int i = 0; i < list_.count((Radio)k) && taken < RADAR_PER_RADIO; i++) {
      const Signal& s = *list_.at((Radio)k, i);
      const Direction* d = nullptr;
      for (int j = 0; j < heardN_; j++) if (heard_[j].radio == s.radio && heard_[j].addr == s.addr) d = &heard_[j].dir;
      if (!d) continue;
      Blip& b = blips_[blipN_];
      b.radio = s.radio; b.rssi = s.level(); b.angle = 0;
      if (final) {
        Side side = d->solve(b.angle);
        b.known = side == Side::Found;
        blipNote_[blipN_] = b.known ? sideName(b.angle) : side == Side::TooFew ? "too few readings to tell" : "no clear side";
      } else {
        if (d->count() < 2) continue;
        b.known = true; b.angle = d->strongestAt();  // a first guess, shown while you turn
      }
      char n[NAME_MAX_LEN + 1];
      label(s, false, n, sizeof n);
      shortName(n, blipName_[blipN_]);
      blipN_++; taken++;
    }
  }
}

void App::finishTurn(uint32_t now) {
  meter_.stop();
  turn_ = Turn::Done; doneAt_ = lastPress_ = now; blipSel_ = 0;  // finishing a turn counts as using it
  collectBlips(true);
  list_.keepAll(false);
}

RadioMode App::radioMode() const {
  if (booting_) return RadioMode::Normal;
  if (turn_ == Turn::Turning) return RadioMode::RadarTurn;
  return view_ == Tab::Flock ? RadioMode::FlockView : RadioMode::Normal;
}

// ---- buttons ----

void App::go(Tab t, uint32_t now) {
  if (turn_ == Turn::Turning) { meter_.stop(); turn_ = Turn::None; list_.keepAll(false); }
  view_ = t; open_ = paused_ = onReport_ = openReport_ = false; selId_ = 0; selPos_ = 0;
  list_.keepFlock(t == Tab::Flock);
  if (t == Tab::Radar && turn_ == Turn::None) startTurn();
  if (t == Tab::Flock) {  // these are now on screen
    int k = 0;
    for (int i = 0; i < queued_; i++) if (queue_[i].kind != Warn::Flock) queue_[k++] = queue_[i];
    queued_ = k;
  }
  (void)now;
}

void App::press(Btn b, Press p, uint32_t now) {
  if (p == Press::None) return;
  lastPress_ = now;
  if (b == Btn::Bottom && p == Press::Hold) { off_ = true; return; }
  if (booting_) { booting_ = false; revealUntil_ = now; return; }
  if (warningShown()) { for (int i = 1; i < queued_; i++) queue_[i - 1] = queue_[i]; queued_--; resting_ = false; return; }
  if (lowShown_) { lowShown_ = false; return; }
  if (resting_) { resting_ = false; return; }
  helpUntil_ = now + HELP_MS;

  if (b == Btn::Top && p == Press::Tap) { go((Tab)(((int)view_ + 1) % 5), now); return; }

  if (view_ == Tab::Radar) {
    if (b == Btn::Top) startTurn();
    else if (turn_ == Turn::Done && blipN_) blipSel_ = (blipSel_ + 1) % blipN_;
    return;
  }

  if (open_) {
    if (b == Btn::Top) { open_ = paused_ = false; return; }
    if (paused_) { paused_ = false; return; }
    if (opened_.tracker == Tracker::Separated && (isMine(opened_) || opened_.level() >= SAVE_LEVEL)) {
      if (isMine(opened_)) mine_.remove(opened_.addr);
      else { mine_.add(opened_.addr); watch_.forget(opened_.addr); }
      mineChanged_ = true;
      return;
    }
    makeDetail(frozen_, now);
    paused_ = true; pausedAt_ = now;
    return;
  }

  const Signal* rows[2 * LIST_MAX];
  int n = visible(rows, now);
  if (view_ == Tab::Flock && nearN_ && (openReport_ || onReport_ || !n || b == Btn::Bottom)) {
    if (openReport_ && b == Btn::Top) { openReport_ = false; return; }
    if (b == Btn::Bottom) { flockStep(rows, n); list_.hold(now); return; }
    report_ = near_[reportIndex()];
    openReport_ = onReport_ = true;
    return;
  }
  if (!n) return;
  int i = selected(rows, n);
  list_.hold(now);
  if (b == Btn::Top) { open_ = true; opened_ = *rows[i]; selId_ = opened_.id; selPos_ = i; return; }
  selPos_ = (i + 1) % n;
  selId_ = rows[selPos_]->id;
}

// ---- reported cameras ----

void App::place(const Gps& g, uint32_t now) {
  gpsTalks_ = g.connected(now);
  gpsEver_ = gpsEver_ || gpsTalks_;
  if (!cams_ || !cams_->count() || !g.hasFix(now)) return;  // keep the last distances if the GPS drops out
  nearN_ = cams_->nearest(g.lat(), g.lon(), NEARBY_M, near_, REPORTS_MAX, nearTotal_);
  listAge_ = listAgeDays(cams_->date(), g.date());
  placed_ = true; placedAt_ = now;
  if (openReport_) for (int i = 0; i < nearN_; i++) if (near_[i].lat == report_.lat && near_[i].lon == report_.lon) { report_ = near_[i]; break; }
}

// The chosen reported camera's place in the list, or the nearest one if it is out of range now.
int App::reportIndex() const {
  for (int i = 0; i < nearN_; i++) if (near_[i].lat == report_.lat && near_[i].lon == report_.lon) return i;
  return 0;
}

// Next row: through the heard ones, then the reported ones, then round again.
void App::flockStep(const Signal** rows, int n) {
  if (openReport_) { report_ = near_[(reportIndex() + 1) % nearN_]; return; }
  int at = onReport_ || !n ? n + reportIndex() : selected(rows, n);
  at = (at + 1) % (n + nearN_);
  onReport_ = at >= n;
  if (onReport_) report_ = near_[at - n];
  else { selPos_ = at; selId_ = rows[at]->id; }
}

static void distanceText(float m, char number[8], const char*& unit) {
  float mi = m / 1609.344f;
  if (mi < 0.1f) {
    int ft = (int)lroundf(m * 3.28084f / 50) * 50;
    snprintf(number, 8, "%d", ft < 50 ? 50 : ft); unit = "ft";
  } else {
    snprintf(number, 8, "%.1f", (double)mi); unit = "mi";
  }
}

static void lostText(uint32_t ms, char* out, size_t cap) {
  char a[16];
  agoText(ms, a, sizeof a);
  snprintf(out, cap, "GPS lost %s", a);
}

void App::renderFlock(Canvas& c, uint32_t now, const Signal** s, int n, int sel) {
  FlockPage p;
  FlockRow r[FLOCK_ROWS];
  ReportRow q[REPORT_ROWS];
  bool onReport = nearN_ && (onReport_ || !n);
  int rows = nearN_ ? FLOCK_ROWS_SPLIT : FLOCK_ROWS;
  int top = sel >= rows ? sel - rows + 1 : 0;
  for (; p.nHeard < rows && top + p.nHeard < n; p.nHeard++) {
    const Signal& g = *s[top + p.nHeard];
    FlockRow& w = r[p.nHeard];
    label(g, true, w.name, sizeof w.name);
    w.radio = g.radio; w.rssi = g.level(); w.ago = since(now, g.lastHeard);
    w.strong = isStrong(g.clue); w.quiet = w.ago > FLOCK_TIMEOUT_MS;
  }
  static const char* BRAND[] = {"brand unknown", "Flock", "other brand"};
  int at = onReport ? reportIndex() : 0, first = at >= REPORT_ROWS ? at - REPORT_ROWS + 1 : 0;
  for (; p.nReported < REPORT_ROWS && first + p.nReported < nearN_; p.nReported++) {
    const Near& e = near_[first + p.nReported];
    ReportRow& w = q[p.nReported];
    char num[8]; const char* unit;
    distanceText(e.meters, num, unit);
    snprintf(w.distance, sizeof w.distance, "%.6s %s", num, unit);
    w.brand = BRAND[(int)e.kind]; w.way = compassWord(e.bearing);
  }
  char where[31], foot[31];
  p.battery = battery_; p.channel = channel_;
  p.heard = r; p.totalHeard = n; p.selHeard = onReport || !n ? -1 : sel - top;
  p.reported = q; p.totalReported = nearTotal_; p.selReported = onReport ? at - first : -1;
  if (placed_ && since(now, placedAt_) > 15000) { lostText(since(now, placedAt_), where, sizeof where); p.where = where; }
  if (listAge_ > OLD_LIST_DAYS) { snprintf(foot, sizeof foot, "this list is %d months old", listAge_ / 30); p.foot = foot; }
  bool list = cams_ && cams_->count();
  const char* const* note = !list ? NOTE_NO_LIST : placed_ ? NOTE_NONE : gpsTalks_ || (!gpsEver_ && since(now, bootAt_) < 10000) ? NOTE_FINDING : NOTE_NO_GPS;
  p.note1 = note[0]; p.note2 = note[1];
  drawFlock(c, p);
}

void App::renderReport(Canvas& c, uint32_t now) {
  static const char* TITLE[] = {"Camera, brand unknown", "Flock camera", "Camera, other brand"};
  static const char* MONTH[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  char num[8], date[16]; const char* unit;
  distanceText(report_.meters, num, unit);
  uint32_t d = cams_->date();
  snprintf(date, sizeof date, "%s %d, %d", MONTH[(d / 100 % 100 + 11) % 12], (int)(d % 100), (int)(d / 10000 % 10000));
  drawReported(c, battery_, {TITLE[(int)report_.kind], num, unit, compassWord(report_.bearing), since(now, placedAt_) > 15000 ? "GPS lost" : "straight line",
                             report_.faces < 0 ? "" : compassWord((float)report_.faces), date});
}

void App::tick(uint32_t now) {
  if (booting_ && since(now, bootAt_) >= (uint32_t)(BOOT_LIST_AT * 1000)) { booting_ = false; revealUntil_ = bootAt_ + (uint32_t)(BOOT_END * 1000); lastPress_ = now; }
  list_.tick(now);

  Addr a;
  if (watch_.due(now, a) && !mine_.has(a)) { char t[25]; snprintf(t, sizeof t, "near you for %d min", watch_.minutes(a, now)); warn(Warn::Tracker, t); }

  if (open_) {
    const Signal* s = list_.byId(opened_.id);
    if (!s) s = list_.find(opened_.radio, opened_.addr);  // it came back after being dropped
    if (s) opened_ = *s;
  }

  if (battery_ >= 0 && battery_ <= 5 && battery_ < lowSeen_ - 1 && !booting_) { lowShown_ = true; lowSeen_ = battery_; }
  if (battery_ > 10) { lowSeen_ = 101; lowShown_ = false; }
  if (battery_ != 0) empty_ = false;
  else if (!empty_) { empty_ = true; emptySince_ = now; }
  else if (since(now, emptySince_) > 30000) off_ = true;

  bool awake = booting_ || open_ || view_ == Tab::Flock || turn_ == Turn::Turning;
  if (awake) resting_ = false;
  else if (since(now, lastPress_) >= REST_AFTER_MS) { if (!resting_) { selId_ = 0; selPos_ = 0; } resting_ = true; }
}

// ---- what the screen shows ----

void App::label(const Signal& s, bool flockView, char* out, size_t cap) const {
  const uint8_t* b = s.addr.b;
  if (isStrong(s.clue) || (flockView && !s.name[0])) snprintf(out, cap, "flock? %02x:%02x", b[4], b[5]);
  else if (s.tracker != Tracker::None) snprintf(out, cap, "%s %02x:%02x", isMine(s) ? "my tag" : "tracker?", b[4], b[5]);
  else if (s.name[0]) snprintf(out, cap, "%s", s.name);
  else if (s.network) snprintf(out, cap, "(hidden)");
  else addrText(s.addr, out, cap);
}

int App::visible(const Signal** out, uint32_t now) const {
  int n = 0;
  if (view_ == Tab::Flock) {
    for (int pass = 0; pass < 3; pass++)  // strong, then weak, then gone quiet
      for (int k = 0; k < 2; k++)
        for (int i = 0; i < list_.count((Radio)k); i++) {
          const Signal* s = list_.at((Radio)k, i);
          if (s->clue == Clue::None) continue;
          int want = since(now, s->lastHeard) > FLOCK_TIMEOUT_MS ? 2 : isStrong(s->clue) ? 0 : 1;
          if (want != pass) continue;
          int at = n++;
          for (; at > 0 && pass < 2 && out[at - 1]->radio != s->radio && (isStrong(out[at - 1]->clue) ? 0 : 1) == pass && out[at - 1]->smooth < s->smooth; at--) out[at] = out[at - 1];
          out[at] = s;
        }
    return n;
  }
  for (int k = 0; k < 2; k++) {
    if (view_ == Tab::Wifi && k == 1) continue;
    if (view_ == Tab::Bt && k == 0) continue;
    if (k == 1 && linkLost(now)) continue;
    int max = view_ == Tab::Both ? 5 : LIST_MAX;
    for (int i = 0; i < list_.count((Radio)k) && i < max; i++) out[n++] = list_.at((Radio)k, i);
  }
  return n;
}

int App::selected(const Signal** rows, int n) const {
  if (selId_) for (int i = 0; i < n; i++) if (rows[i]->id == selId_) return i;
  return selId_ ? (selPos_ < n ? selPos_ : n - 1) : 0;
}

Row App::makeRow(const Signal& s, bool sel, uint32_t now) const {
  Row r;
  label(s, false, r.name, sizeof r.name);
  r.rssi = s.level();
  auto note = [&](const char* t, bool red) { snprintf(r.note, sizeof r.note, "%s", t); r.noteRed = r.bang = red; };
  if (isStrong(s.clue)) note("possible Flock camera", true);
  else if (isMine(s)) note("mine", false);
  else if (s.tracker == Tracker::Separated) note("possible tracker", true);
  else if (s.tracker == Tracker::OwnerNear) note("owner near", false);
  else if (s.network && isAttacked(s.addr, now)) { note(sel ? "devices kicked off?" : "", true); }
  else if (sel && s.network) snprintf(r.note, sizeof r.note, "channel %d, %s", s.channel, s.locked ? "locked" : "open");
  else if (sel) {
    char a[16]; agoText(since(now, s.lastHeard), a, sizeof a);
    snprintf(r.note, sizeof r.note, "heard %s", strcmp(a, "now") ? a : "just now");
  }
  return r;
}

static const char* trend(const Signal& s) {
  if (s.level() >= HERE_LEVEL) return "right here";
  int a = 0, b = 0, na = 0, nb = 0;
  for (int i = 0; i < 5; i++) {
    int8_t x = s.history(HISTORY - 1 - i), y = s.history(HISTORY - 6 - i);
    if (x != NO_READING) { a += x; na++; }
    if (y != NO_READING) { b += y; nb++; }
  }
  if (!na || !nb) return "about the same";
  float d = (float)a / na - (float)b / nb;
  return d >= 3 ? "getting warmer" : d <= -3 ? "getting colder" : "about the same";
}

static const char* clueText(Clue c) {
  switch (c) {
    case Clue::WifiProbe: return "searches for Wi-Fi like one";
    case Clue::WifiAddress: return "address registered to Flock";
    case Clue::WifiName: return "named like a setup hotspot";
    case Clue::BleName: return "a Bluetooth name they use";
    case Clue::BleService: return "a Bluetooth service they use";
    case Clue::BleSerial: return "sends a serial like theirs";
    case Clue::BleMaker: return "maker ID other gear shares";
    default: return "";
  }
}

void App::makeDetail(Detail& d, uint32_t now) const {
  const Signal& s = opened_;
  bool flock = isStrong(s.clue) || (view_ == Tab::Flock && s.clue != Clue::None);
  uint32_t quiet = since(now, s.lastHeard);
  char ago[16];
  agoText(quiet, ago, sizeof ago);
  d = Detail();
  d.radio = s.radio;
  d.tab = view_ == Tab::Flock ? Tab::Flock : s.radio == Radio::Wifi ? Tab::Wifi : Tab::Bt;
  label(s, view_ == Tab::Flock, d.name, sizeof d.name);
  d.name[COLS] = 0;
  if (flock) snprintf(d.info, sizeof d.info, "heard on %s, %s", s.radio == Radio::Wifi ? "Wi-Fi" : "Bluetooth", ago);
  else if (quiet > 10000) snprintf(d.info, sizeof d.info, "last heard %s", ago);
  else if (s.network) snprintf(d.info, sizeof d.info, "channel %d, %s", s.channel, s.locked ? "locked" : "open");
  else addrText(s.addr, d.info, sizeof d.info);

  auto flag = [&](const char* t, bool red) { snprintf(d.flag, sizeof d.flag, "%s", t); d.flagRed = red; };
  if (flock) {
    if (isStrong(s.clue)) flag("! possible Flock camera", true);
    snprintf(d.foot1, sizeof d.foot1, "%s match", isStrong(s.clue) ? "strong" : "weak");
    snprintf(d.foot2, sizeof d.foot2, "%s", clueText(s.clue));
  } else if (isMine(s)) {
    flag("mine until its address changes", false);
    snprintf(d.foot2, sizeof d.foot2, "bottom: not mine");
  } else if (s.tracker == Tracker::Separated) {
    char t[31]; snprintf(t, sizeof t, "! possible tracker, %d min", watch_.minutes(s.addr, now) % 10000);
    flag(t, true);
    d.foot2Bright = s.level() >= SAVE_LEVEL;
    snprintf(d.foot2, sizeof d.foot2, d.foot2Bright ? "yours? bottom: mark as mine" : "yours? hold it close to save");
  } else if (s.tracker == Tracker::OwnerNear) {
    flag("tracker, its owner is near", false);
  } else if (s.network && isAttacked(s.addr, now)) {
    flag("! devices being kicked off?", true);
  }
  d.rssi = s.level();
  d.trend = quiet > 10000 ? "gone quiet" : trend(s);
  for (int i = 0; i < HISTORY; i++) d.hist[i] = s.history(i);
}

void App::render(Canvas& c, uint32_t now) {
  if (booting_) {
    bool heard = linkEver_ && !linkLost(now);
    BootInfo b{memory_, heard ? "on the wire" : "not heard", heard, battery_, list_.count(Radio::Wifi), list_.count(Radio::Ble)};
    drawBoot(c, since(now, bootAt_) / 1000.0, b);
    return;
  }
  bool warning = warningShown();
  if (resting_) drawIdle(c, warning, list_.count(Radio::Wifi), list_.count(Radio::Ble), battery_);
  else if (lowShown_ && !warning) { drawLowBattery(c, battery_); return; }
  else renderView(c, now);
  if (warning) {
    static const char* W[] = {"possible tracker", "possible Wi-Fi attack", "possible Flock camera"};
    drawWarning(c, W[(int)queue_[0].kind], queue_[0].detail);
  }
}

void App::renderView(Canvas& c, uint32_t now) {
  bool help = !reached(now, helpUntil_) && !warningShown();
  static const char* NEXT[] = {"Wi-Fi", "BT", "radar", "flock", "both"};
  const char* next = NEXT[(int)view_];

  if (openReport_) { renderReport(c, now); return; }
  if (open_) {
    Detail d;
    if (paused_) { d = frozen_; d.pausedFor = since(now, pausedAt_) / 1000; }
    else makeDetail(d, now);
    drawDetail(c, battery_, d);
    if (help && !d.foot1[0] && !d.foot2[0]) drawHints(c, next, "back", paused_ ? "go on" : "pause", "off");
    return;
  }

  if (view_ == Tab::Radar) {
    if (!motion_) { drawNoMotionChip(c, battery_); return; }
    RadarView v;
    v.battery = battery_; v.turning = turn_ != Turn::Done; v.blips = blips_;
    if (v.turning) { collectBlips(false); v.arm = meter_.heading(); }
    else { v.arm = since(now, doneAt_) % SWEEP_MS * 360.f / SWEEP_MS; v.sel = blipN_ ? blipSel_ : -1; }
    v.n = blipN_;
    char note[31] = "";
    if (v.sel >= 0) { v.name = blipName_[v.sel]; snprintf(note, sizeof note, "%s%s", blips_[v.sel].known ? "roughly " : "", blipNote_[v.sel]); v.note = note; }
    drawRadar(c, v);
    return;
  }

  const Signal* s[2 * LIST_MAX];
  int n = visible(s, now), sel = selected(s, n);

  if (view_ == Tab::Flock) {
    renderFlock(c, now, s, n, sel);
    if (help && !n && !nearN_) drawHints(c, next, nullptr, nullptr, "off");
    return;
  }

  if (view_ == Tab::Both) {
    Row w[5], b[5];
    int nw = 0, nb = 0;
    for (int i = 0; i < n; i++) { Row r = makeRow(*s[i], i == sel, now); if (s[i]->radio == Radio::Wifi) w[nw++] = r; else b[nb++] = r; }
    int reveal = reached(now, revealUntil_) ? 99 : (int)((since(now, bootAt_) / 1000.0 - BOOT_LIST_AT) * 14) + 1;
    drawBoth(c, battery_, list_.count(Radio::Wifi), w, nw, list_.count(Radio::Ble), b, nb, sel, linkLost(now), reveal);
  } else {
    Radio k = view_ == Tab::Wifi ? Radio::Wifi : Radio::Ble;
    if (k == Radio::Ble && linkLost(now)) drawLost(c, battery_);
    else if (!n) drawEmpty(c, k, battery_);
    else {
      Row r[7];
      int top = sel > 6 ? sel - 6 : 0, m = 0;
      for (; m < 7 && top + m < n; m++) r[m] = makeRow(*s[top + m], top + m == sel, now);
      drawList(c, k, battery_, n, r, m, sel - top);
    }
  }
  if (help) drawHints(c, next, "open", "next", "off");
}

}  // namespace snifr
