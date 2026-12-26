// Logic tests that run on a computer. Every radio frame here is made up; nothing is transmitted.
#include "check.h"
#include "adv.h"
#include "attack.h"
#include "battery.h"
#include "button.h"
#include "frames.h"
#include "link.h"
#include "mine.h"
#include "planner.h"
#include "radar.h"
#include "signals.h"
#include "trackers.h"
#include <cmath>
using namespace snifr;
typedef std::vector<uint8_t> Bytes;

static Addr addr(int a, int b, int c, int d, int e, int f) { return Addr{{(uint8_t)a, (uint8_t)b, (uint8_t)c, (uint8_t)d, (uint8_t)e, (uint8_t)f}}; }
static Sighting wifi(int id, int rssi, const char* name = "net") {
  Sighting s; s.radio = Radio::Wifi; s.addr = addr(2, 0, 0, 0, 0, id); s.rssi = rssi; s.channel = 6; s.network = true;
  strncpy(s.name, name, sizeof s.name - 1); return s;
}
static Sighting ble(int id, int rssi) { Sighting s = wifi(id, rssi, "gadget"); s.radio = Radio::Ble; s.network = false; return s; }

// ---- signal list ----
TEST(list_is_strongest_first) {
  SignalList l; l.hear(wifi(1, -80), 0); l.hear(wifi(2, -40), 0); l.hear(wifi(3, -60), 0); l.tick(10);
  CHECK_EQ(l.count(Radio::Wifi), 3);
  CHECK_EQ(l.at(Radio::Wifi, 0)->addr.b[5], 2); CHECK_EQ(l.at(Radio::Wifi, 2)->addr.b[5], 1);
}
TEST(row_drops_after_30_seconds) {
  SignalList l; l.hear(wifi(1, -50), 0); l.tick(29900); CHECK_EQ(l.count(Radio::Wifi), 1);
  l.tick(30100); CHECK_EQ(l.count(Radio::Wifi), 0);
}
TEST(flock_wifi_row_drops_after_60_seconds_unless_kept) {
  Sighting s = wifi(1, -70, ""); s.network = false; s.clue = Clue::WifiProbe;
  SignalList l; l.hear(s, 0); l.tick(59000); CHECK_EQ(l.count(Radio::Wifi), 1);
  l.keepFlock(true); l.tick(90000); CHECK_EQ(l.count(Radio::Wifi), 1);
  l.keepFlock(false); l.tick(90100); CHECK_EQ(l.count(Radio::Wifi), 0);
}
TEST(order_holds_after_a_tap) {
  SignalList l; l.hear(wifi(1, -40), 0); l.hear(wifi(2, -60), 0); l.tick(0);
  l.hold(1000);
  for (int t = 1100; t < 3900; t += 200) { l.hear(wifi(2, -20), t); l.tick(t); CHECK_EQ(l.at(Radio::Wifi, 0)->addr.b[5], 1); }
  l.tick(4100); CHECK_EQ(l.at(Radio::Wifi, 0)->addr.b[5], 2);
}
TEST(list_keeps_the_strongest_64) {
  SignalList l; for (int i = 0; i < 64; i++) l.hear(ble(i, -50 - i / 2), 0);
  l.hear(ble(100, -95), 1); CHECK_EQ(l.count(Radio::Ble), 64); CHECK(!l.find(Radio::Ble, addr(2, 0, 0, 0, 0, 100)));
  l.hear(ble(101, -30), 2); CHECK_EQ(l.count(Radio::Ble), 64); CHECK(l.find(Radio::Ble, addr(2, 0, 0, 0, 0, 101)));
  CHECK(!l.find(Radio::Ble, addr(2, 0, 0, 0, 0, 63)));
}
TEST(a_full_list_never_drops_a_flagged_row) {
  SignalList l; Sighting t = ble(200, -99); t.tracker = Tracker::Separated; l.hear(t, 0);
  for (int i = 0; i < 80; i++) l.hear(ble(i, -50), 1);
  CHECK(l.find(Radio::Ble, t.addr) != nullptr);
}
TEST(strength_is_evened_out_but_raw_is_kept) {
  SignalList l; l.hear(wifi(1, -50), 0); l.hear(wifi(1, -80), 500);
  const Signal* s = l.find(Radio::Wifi, addr(2, 0, 0, 0, 0, 1));
  CHECK_EQ(s->raw, -80); CHECK(s->level() < -50 && s->level() > -70);
}
TEST(history_has_one_reading_a_second) {
  SignalList l; for (int t = 0; t <= 5000; t += 500) { l.hear(wifi(1, -50), t); l.tick(t); }
  const Signal* s = l.find(Radio::Wifi, addr(2, 0, 0, 0, 0, 1));
  int n = 0; for (int i = 0; i < 30; i++) n += s->history(i) != NO_READING; CHECK_EQ(n, 6); CHECK_EQ(s->history(29), -50);
}
TEST(a_later_nameless_sighting_keeps_the_name) {
  SignalList l; l.hear(ble(1, -50), 0); Sighting s = ble(1, -50); s.name[0] = 0; l.hear(s, 10);
  CHECK_EQ(std::string(l.at(Radio::Ble, 0)->name), "gadget");
}
TEST(names_become_plain_ascii) {
  char out[33]; plainName("Caf\xC3\xA9 \xF0\x9F\x90\xB6!", 11, out, sizeof out); CHECK_EQ(std::string(out), "Caf? ?!");
  plainName("a\nb\x01", 4, out, sizeof out); CHECK_EQ(std::string(out), "a?b?");
}

// ---- buttons ----
TEST(twenty_taps_give_twenty_moves) {
  Button b(600); int n = 0; uint32_t t = 0; auto run = [&](bool d, int ms) { for (int i = 0; i < ms; i += 5) { t += 5; if (b.update(d, t) == Press::Tap) n++; } };
  run(false, 100);
  for (int i = 0; i < 20; i++) { run(true, 5); run(false, 5); run(true, 5); run(false, 5); run(true, 90); run(false, 5); run(true, 5); run(false, 120); }
  CHECK_EQ(n, 20);
}
TEST(a_hold_fires_once_and_is_not_a_tap) {
  Button b(600); int taps = 0, holds = 0; auto feed = [&](bool d, uint32_t t) { Press p = b.update(d, t); taps += p == Press::Tap; holds += p == Press::Hold; };
  for (uint32_t t = 0; t < 100; t += 10) feed(false, t);
  for (uint32_t t = 100; t < 2000; t += 10) feed(true, t);
  for (uint32_t t = 2000; t < 2200; t += 10) feed(false, t);
  CHECK_EQ(taps, 0); CHECK_EQ(holds, 1);
}
TEST(button_held_at_power_on_does_nothing) {
  Button b(600); for (uint32_t t = 0; t < 5000; t += 10) CHECK(b.update(true, t) == Press::None);
  CHECK(b.update(false, 5000) == Press::None); CHECK(b.update(false, 5100) == Press::None);
}

// ---- link between the boards ----
TEST(link_line_survives_the_trip) {
  Sighting s = ble(7, -67); strcpy(s.name, "My, *odd* name"); s.tracker = Tracker::Separated; s.clue = Clue::BleName;
  char line[LINK_LINE]; int n = encodeDevice(s, line, sizeof line); CHECK(n > 0);
  LinkReader r; int got = 0; Sighting o; for (int i = 0; i < n; i++) if (r.feed(line[i]) == LinkMsg::Device) { got++; o = r.device(); }
  CHECK_EQ(got, 1); CHECK_EQ(std::string(o.name), s.name); CHECK_EQ(o.rssi, -67); CHECK(o.addr == s.addr);
  CHECK(o.tracker == Tracker::Separated); CHECK(o.clue == Clue::BleName); CHECK(o.radio == Radio::Ble);
}
TEST(link_skips_damaged_lines_and_recovers) {
  char line[LINK_LINE]; int n = encodeDevice(ble(7, -67), line, sizeof line); LinkReader r;
  for (int flip = 0; flip < n - 1; flip++) { int got = 0; for (int i = 0; i < n; i++) got += r.feed(i == flip ? line[i] ^ 1 : line[i]) != LinkMsg::None; CHECK_EQ(got, 0); }
  for (int i = 0; i < 5000; i++) CHECK(r.feed((char)(i * 37)) == LinkMsg::None);
  r.feed('\n'); int got = 0; for (int i = 0; i < n; i++) got += r.feed(line[i]) == LinkMsg::Device; CHECK_EQ(got, 1);
}
TEST(heartbeat_is_understood) {
  char line[LINK_LINE]; int n = encodeHeartbeat(line, sizeof line); LinkReader r; int got = 0;
  for (int i = 0; i < n; i++) got += r.feed(line[i]) == LinkMsg::Heartbeat; CHECK_EQ(got, 1);
}

// ---- Bluetooth adverts ----
static Bytes ad(uint8_t type, Bytes d) { Bytes o{(uint8_t)(d.size() + 1), type}; o.insert(o.end(), d.begin(), d.end()); return o; }
static Bytes txt(const char* s) { return Bytes(s, s + strlen(s)); }
static Bytes operator+(Bytes a, const Bytes& b) { a.insert(a.end(), b.begin(), b.end()); return a; }
static AdvInfo adv(const Bytes& b) { return parseAdv(b.data(), b.size()); }
static Bytes findMy(int len, int status) { Bytes d{0x4C, 0, 0x12, (uint8_t)len, (uint8_t)status}; d.resize(4 + len); return ad(0xFF, d); }
TEST(airtag_away_from_owner_is_a_tracker) {
  CHECK(adv(findMy(0x19, 0x10)).tracker == Tracker::Separated);
  CHECK(adv(findMy(0x19, 0x20)).tracker == Tracker::Separated);
}
TEST(airtag_near_owner_is_marked_owner_near) { CHECK(adv(findMy(0x02, 0x10)).tracker == Tracker::OwnerNear); }
TEST(airpods_and_iphones_are_not_trackers) {
  CHECK(adv(findMy(0x19, 0x30)).tracker == Tracker::None); CHECK(adv(findMy(0x19, 0x00)).tracker == Tracker::None);
  CHECK(adv(ad(0xFF, {0x4C, 0, 0x10, 5, 1, 2, 3, 4, 5})).tracker == Tracker::None);
}
TEST(new_style_tracker_uses_the_near_owner_bit) {
  CHECK(adv(ad(0x16, {0xB2, 0xFC, 1, 0, 9, 9})).tracker == Tracker::Separated);
  CHECK(adv(ad(0x16, {0xB2, 0xFC, 1, 1, 9, 9})).tracker == Tracker::OwnerNear);
}
TEST(flock_bluetooth_strong_clues) {
  CHECK(adv(ad(9, txt("Penguin-0123456789"))).clue == Clue::BleName);
  CHECK(adv(ad(9, txt("FS Ext Battery"))).clue == Clue::BleName);
  CHECK(adv(ad(7, {0x6f, 0x2e, 0x17, 0xdf, 0x14, 0x18, 0xe5, 0x9f, 0xa8, 0x46, 0x32, 0x95, 0x38, 0xbb, 0xcc, 0xe8})).clue == Clue::BleService);
  CHECK(adv(ad(0xFF, Bytes{0xC8, 9, 0} + txt("TN72023022000771"))).clue == Clue::BleSerial);
}
TEST(flock_bluetooth_near_misses) {
  CHECK(adv(ad(0xFF, {0xC8, 9, 1, 2, 3})).clue == Clue::BleMaker); CHECK(!isStrong(Clue::BleMaker));
  CHECK(adv(ad(9, txt("Penguin-012345678"))).clue == Clue::None);
  CHECK(adv(ad(9, txt("Penguin-01234567890"))).clue == Clue::None);
  CHECK(adv(ad(9, txt("0123456789"))).clue == Clue::None); CHECK(adv(ad(9, txt("DfuTarg"))).clue == Clue::None);
  CHECK(adv(ad(3, {0x00, 0x31})).clue == Clue::None);
  CHECK(adv(ad(0xFF, Bytes{0x4C, 0} + txt("TN72023022000771"))).clue == Clue::None);
}
TEST(damaged_adverts_are_safe) {
  Bytes b = findMy(0x19, 0x10); for (size_t n = 0; n < b.size(); n++) { Bytes c(b.begin(), b.begin() + n); CHECK(adv(c).tracker == Tracker::None); }
  for (int a = 0; a < 256; a++) for (int c = 0; c < 256; c += 5) { Bytes r{(uint8_t)a, (uint8_t)c, 0xFF, 0x4C, 0, 0x12, 9}; adv(r); }
}

// ---- Wi-Fi frames ----
static Bytes frame(uint8_t fc, Addr from, Addr bssid, Bytes body) {
  Bytes f{fc, 0, 0, 0, 255, 255, 255, 255, 255, 255}; f.insert(f.end(), from.b, from.b + 6); f.insert(f.end(), bssid.b, bssid.b + 6); f.push_back(0); f.push_back(0); return f + body;
}
static Bytes flockTags(Bytes ssid = {}) {
  Bytes b{0, (uint8_t)ssid.size()}; b = b + ssid;
    return b + Bytes{2, 1, 0} + Bytes{12, 1, 0} + Bytes{127, 2, 0, 0} + Bytes{221, 7, 0x50, 0x6f, 0x9a, 0x16, 3, 1, 3} + Bytes{45, 2, 1, 1} + Bytes{191, 1, 0} + Bytes{221, 7, 0, 0x50, 0xf2, 8, 0, 0, 0};
}
static const Addr ANY = addr(255, 255, 255, 255, 255, 255), CAM = addr(0x70, 0xc9, 0x4e, 1, 2, 3);
static FrameInfo look(const Bytes& b) { return inspectFrame(b.data(), b.size()); }
TEST(flock_probe_with_prefix_and_fingerprint_matches) {
  FrameInfo f = look(frame(0x40, CAM, ANY, flockTags())); CHECK(f.kind == FrameKind::Flock); CHECK(f.clue == Clue::WifiProbe); CHECK(f.addr == CAM);
  CHECK(look(frame(0x40, addr(0x82, 0x6b, 0xf2, 1, 2, 3), ANY, flockTags())).kind == FrameKind::Flock);
}
TEST(flock_probe_near_misses) {
  CHECK(look(frame(0x40, CAM, ANY, {0, 0, 1, 1, 2})).kind == FrameKind::Other);                 // prefix, wrong fingerprint
  CHECK(look(frame(0x40, addr(2, 2, 2, 2, 2, 2), ANY, flockTags())).kind == FrameKind::Other);  // fingerprint, wrong prefix
  CHECK(look(frame(0x40, CAM, ANY, flockTags(txt("Home")))).kind == FrameKind::Other);          // asks for a named network
  CHECK(look(frame(0x40, CAM, ANY, flockTags() + Bytes{50, 1, 0})).kind == FrameKind::Other);   // one extra tag
  CHECK(look(frame(0x80, CAM, CAM, Bytes(12) + flockTags())).kind == FrameKind::Other);         // not a probe request
  Bytes v = flockTags(); v.back() = 1; CHECK(look(frame(0x40, CAM, ANY, v)).kind == FrameKind::Other);
}
TEST(cut_off_frames_are_safe) {
  Bytes f = frame(0x40, CAM, ANY, flockTags()); for (size_t n = 0; n < f.size(); n++) { Bytes c(f.begin(), f.begin() + n); CHECK(look(c).kind != FrameKind::Flock); }
}
TEST(flock_registered_address_matches_in_any_frame) {
  Addr fs = addr(0xb4, 0x1e, 0x52, 1, 2, 3); CHECK(look(frame(0x80, fs, fs, {})).clue == Clue::WifiAddress);
  CHECK(clueForNetwork(fs, "x") == Clue::WifiAddress);
}
TEST(flock_hotspot_name_is_only_a_weak_clue) {
  Addr a = addr(2, 2, 2, 2, 2, 2); CHECK(clueForNetwork(a, "Flock-9FA2b0") == Clue::WifiName); CHECK(!isStrong(Clue::WifiName));
  for (const char* n : {"Flock-9FA2b", "Flock-9FA2b00", "Flock-9FA2bG", "flock-9FA2b0", "My Flock-9FA2b0", ""}) CHECK(clueForNetwork(a, n) == Clue::None);
}
TEST(kick_off_frames_are_recognised) {
  Addr r = addr(9, 9, 9, 9, 9, 9);
  CHECK(look(frame(0xC0, r, r, {7, 0})).kind == FrameKind::KickOff); CHECK(look(frame(0xA0, r, r, {8, 0})).addr == r);
  CHECK(look(frame(0x80, r, r, {})).kind == FrameKind::Other); CHECK(look(frame(0x08, r, r, {})).kind == FrameKind::Other);
}
TEST(attack_needs_ten_frames_from_one_router_in_one_listen) {
  AttackCounter c; Addr a = addr(1, 1, 1, 1, 1, 1), b = addr(1, 1, 1, 1, 1, 2);
  for (int i = 0; i < 9; i++) { c.add(a); c.add(b); }
  Addr out; CHECK(!c.finish(out)); for (int i = 0; i < 9; i++) c.add(a); CHECK(!c.finish(out));
  for (int i = 0; i < 40; i++) c.add(addr(5, 0, 0, 0, 0, i)); for (int i = 0; i < 12; i++) c.add(a);
  CHECK(c.finish(out)); CHECK(out == a); CHECK(!c.finish(out));
}

// ---- trackers ----
TEST(tracker_warns_once_after_ten_minutes) {
  TrackerWatch w; Addr a = addr(1, 2, 3, 4, 5, 6), o; int n = 0; uint32_t first = 0;
  for (uint32_t t = 0; t < 30 * 60000u; t += 20000) { w.heard(a, t); if (w.due(t, o)) { n++; if (!first) first = t; CHECK(o == a); } }
  CHECK_EQ(n, 1); CHECK(first >= 600000 && first < 640000); CHECK_EQ(w.minutes(a, 15 * 60000), 15);
}
TEST(tracker_timer_survives_short_gaps_but_not_long_ones) {
  TrackerWatch w; Addr a = addr(1, 2, 3, 4, 5, 6), o; w.heard(a, 0); w.heard(a, 4 * 60000); w.heard(a, 8 * 60000); w.heard(a, 11 * 60000); CHECK(w.due(11 * 60000, o));
  TrackerWatch v; v.heard(a, 0); v.heard(a, 11 * 60000); CHECK(!v.due(11 * 60000, o));
}
TEST(forgotten_tracker_never_warns) { TrackerWatch w; Addr a = addr(1, 2, 3, 4, 5, 6), o; w.heard(a, 0); w.heard(a, 240000); w.heard(a, 480000); w.forget(a); w.heard(a, 610000); CHECK(!w.due(610000, o)); }
TEST(mine_keeps_eight_and_drops_the_oldest) {
  MineList m; for (int i = 0; i < 9; i++) m.add(addr(0, 0, 0, 0, 0, i));
  CHECK(!m.has(addr(0, 0, 0, 0, 0, 0))); CHECK(m.has(addr(0, 0, 0, 0, 0, 8))); CHECK_EQ(m.count(), 8);
  MineList n; n.load(m.data(), m.bytes()); CHECK(n.has(addr(0, 0, 0, 0, 0, 1))); n.remove(addr(0, 0, 0, 0, 0, 1)); CHECK_EQ(n.count(), 7);
  MineList bad; bad.load(m.data(), 7); CHECK_EQ(bad.count(), 0);
}
TEST(quiet_list_repeats_only_after_ten_minutes) {
  QuietList q; Addr a = addr(1, 2, 3, 4, 5, 6); CHECK(q.allow(a, 1000)); CHECK(!q.allow(a, 1000 + 599000)); CHECK(q.allow(a, 1000 + 1300000));
}

// ---- Wi-Fi radio turns ----
TEST(radio_alternates_scan_and_listen_and_covers_1_6_11) {
  Planner p; uint16_t used = 1 << 3; bool seen[15] = {}; int scans = 0;
  for (int i = 0; i < 16; i++) { RadioJob j = p.next(RadioMode::Normal, used); if (i % 2 == 0) { CHECK(j.scan); scans++; } else { CHECK(!j.scan); CHECK_EQ(j.ms, 1000); seen[j.channel] = true; } }
  CHECK(seen[1] && seen[3] && seen[6] && seen[11]); CHECK(!seen[4]);
}
TEST(radar_turn_only_scans) { Planner p; for (int i = 0; i < 6; i++) CHECK(p.next(RadioMode::RadarTurn, 0xFFFE).scan); }
TEST(flock_view_only_listens_on_11_6_1) {
  Planner p; int want[] = {11, 6, 1, 11, 6, 1}; for (int w : want) { RadioJob j = p.next(RadioMode::FlockView, 0xFFFE); CHECK(!j.scan); CHECK_EQ(j.channel, w); CHECK_EQ(j.ms, 250); }
}

// ---- radar ----
static double body(double h, double src) { return -60 + 6 * cos((h - src) * M_PI / 180); }
TEST(radar_points_away_from_the_dip) {
  for (int src = 0; src < 360; src += 25) { Direction d; for (int h = 0; h < 360; h += 12) d.add(h, (int)lround(body(h, src) + ((h * 7) % 5 - 2)));
    float a; CHECK(d.solve(a) == Side::Found); double e = fabs(remainder(a - src, 360)); CHECK(e < 25); }
}
TEST(radar_says_unknown_with_few_readings) { Direction d; float a; for (int h = 0; h < 360; h += 90) d.add(h, -60); CHECK(d.solve(a) == Side::TooFew); }
TEST(radar_says_unknown_when_only_half_the_turn_was_heard) { Direction d; float a; for (int h = 0; h < 170; h += 10) d.add(h, (int)body(h, 40)); CHECK(d.solve(a) == Side::TooFew); }
TEST(radar_says_unclear_when_strength_does_not_change) { Direction d; float a; for (int h = 0; h < 360; h += 12) d.add(h, -60 + (h / 12) % 2); CHECK(d.solve(a) == Side::Unclear); }
TEST(sides_have_plain_names) {
  CHECK_EQ(std::string(sideName(0)), "ahead"); CHECK_EQ(std::string(sideName(359)), "ahead"); CHECK_EQ(std::string(sideName(90)), "to your right"); CHECK_EQ(std::string(sideName(225)), "behind, to the left");
}
TEST(turning_right_raises_the_heading_however_the_chip_is_mounted) {
  float up[3][3] = {{0, 1, 0}, {0, 0, -1}, {0.7f, 0.7f, 0}};
  for (auto& u : up) { TurnMeter m; float still[3] = {1.5f, -2, 0.5f}, a[3] = {u[0], u[1], u[2]}; uint32_t t = 0;
    for (; t < 3000; t += 20) m.update(a, still, t);
    m.start(); float n = sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]); float g[3]; for (int i = 0; i < 3; i++) g[i] = still[i] - 6 * u[i] / n;
    for (; t < 33000; t += 20) m.update(a, g, t);
    CHECK(fabs(m.heading() - 180) < 4); }
}

// ---- battery ----
TEST(battery_table) { CHECK_EQ(batteryPercent(4200), 100); CHECK_EQ(batteryPercent(3000), 0); int a = batteryPercent(3820); CHECK(a > 40 && a < 60); CHECK_EQ(batteryPercent(1200), -1); for (int v = 3000; v < 4200; v += 10) CHECK(batteryPercent(v) <= batteryPercent(v + 10)); }

int main() { for (auto& t : tests()) { int b = fails(); t.fn(); printf("%s %s\n", fails() == b ? "ok  " : "FAIL", t.name); } printf("%zu tests, %d failed checks\n", tests().size(), fails()); return fails() != 0; }
