// Runs the whole app on a computer with made-up signals and button presses, and reads the text off its screen.
#include "check.h"
#include <cmath>
#include "app.h"
using namespace snifr;
static uint16_t px[SCREEN_W * SCREEN_H];

struct Sim {
  App app; Canvas c{px}; uint32_t t = 1000;
  explicit Sim(bool skipBoot = true) { app.begin(t, "8 MB"); app.battery(82); app.motionFound(true); if (skipBoot) { tap(Btn::Top); } }
  void press(Btn b, Press p) { app.press(b, p, t); }
  void tap(Btn b) { press(b, Press::Tap); }
  void hold(Btn b) { press(b, Press::Hold); }
  std::function<void()> world = [] {};
  void run(uint32_t ms, uint32_t step = 250) { for (uint32_t e = t + ms; (int32_t)(e - t) > 0;) { t += step; world(); app.linkAlive(t); app.tick(t); } }
  std::string row(int y) { app.render(c, t); std::string s; for (int x = 0; x < COLS; x++) s += cell(x, y); while (!s.empty() && s.back() == ' ') s.pop_back(); return s; }
  bool shows(const char* s) { for (int y = 0; y < ROWS; y++) if (row(y).find(s) != std::string::npos) return true; return false; }
  char cell(int x, int y) { for (int ch = 0; ch < 95; ch++) { bool ok = true; for (int j = 0; j < 16 && ok; j++) for (int i = 0; i < 8; i++) if ((FONT8X16[ch][j] >> (7 - i) & 1) != (c.at(x * 8 + i, y * 16 + j) != 0)) { ok = false; break; } if (ok) return (char)(32 + ch); } return '#'; }
  bool has(Color col) { app.render(c, t); for (auto p : px) if (p == col) return true; return false; }
  Sighting wifi(int id, const char* name, int rssi) { Sighting s; s.network = true; s.channel = 6; s.locked = true; s.addr = Addr{{2, 0, 0, 0, 0, (uint8_t)id}}; s.rssi = rssi; strcpy(s.name, name); return s; }
  Sighting ble(int id, const char* name, int rssi) { Sighting s = wifi(id, name, rssi); s.radio = Radio::Ble; s.network = false; return s; }
  void hear(const Sighting& s) { app.hear(s, t, t); }
  void home() { world = [this] { hear(wifi(1, "Home", -42)); hear(wifi(2, "Garage", -60)); hear(ble(1, "Watch", -48)); hear(ble(2, "", -70)); }; run(1000); }
};

TEST(boot_runs_then_shows_both_and_any_tap_skips_it) {
  Sim s(false); s.home(); s.run(1000); CHECK(s.shows("snifr 0.1")); CHECK(s.shows("on the wire")); s.run(5000); CHECK(!s.shows("Home")); s.run(5500); CHECK(s.shows("Home"));
  Sim q(false); q.home(); q.tap(Btn::Bottom); CHECK(q.shows("Home")); CHECK_EQ(q.row(4).substr(0, 6), "> Home");
}
TEST(boot_says_when_the_bt_board_is_silent) { Sim s(false); s.t += 2300; s.app.tick(s.t); CHECK(s.shows("not heard")); }
TEST(top_tap_goes_round_five_views) {
  Sim s; s.home(); const char* u[] = {"     -----", "           --", "              -----", "                    -----", "----"};
  for (auto w : u) { s.tap(Btn::Top); CHECK_EQ(s.row(1).substr(0, strlen(w)), w); }
}
TEST(bottom_tap_moves_down_and_wraps) {
  Sim s; s.home(); int want[] = {5, 12, 13, 4}; for (int y : want) { s.tap(Btn::Bottom); for (int r = 3; r < 17; r++) CHECK_EQ(s.row(r)[0] == '>', r == y); }
}
TEST(chosen_row_follows_its_signal) {
  Sim s; int a = -40; s.world = [&] { s.hear(s.wifi(1, "Home", a)); s.hear(s.wifi(2, "Garage", -60)); }; s.run(1000);
  s.tap(Btn::Top); s.tap(Btn::Bottom); CHECK_EQ(s.row(5).substr(0, 8), "> Garage"); a = -90; s.run(12000); CHECK_EQ(s.row(3).substr(0, 8), "> Garage");
}
TEST(long_list_scrolls_to_the_chosen_row) {
  Sim s; s.world = [&] { for (int i = 0; i < 12; i++) { char n[16]; snprintf(n, 16, "net%d", i); s.hear(s.wifi(i, n, -40 - 4 * i)); } }; s.run(1000);
  s.tap(Btn::Top); CHECK(!s.shows("net9")); for (int i = 0; i < 9; i++) s.tap(Btn::Bottom); CHECK_EQ(s.row(15).substr(0, 6), "> net9"); CHECK(s.shows("12 heard"));
}
TEST(hold_opens_a_signal_and_goes_back) {
  Sim s; s.home(); s.hold(Btn::Top); CHECK_EQ(s.row(3), "Home"); CHECK_EQ(s.row(4), "channel 6, locked"); CHECK(s.shows("dBm")); s.hold(Btn::Top); CHECK(s.shows("Garage"));
}
TEST(pause_freezes_an_opened_signal) {
  Sim s; int a = -42; s.world = [&] { s.hear(s.wifi(1, "Home", a)); }; s.run(3000); s.hold(Btn::Top); s.tap(Btn::Bottom); CHECK(s.shows("paused"));
  s.app.render(s.c, s.t); std::vector<uint16_t> was(px + 240 * 100, px + 240 * 144); a = -80; s.run(12000); CHECK(s.shows("12 s ago"));
  bool same = true; for (int y = 128; y < 144; y++) for (int x = 0; x < 72; x++) same = same && px[y * 240 + x] == was[(y - 100) * 240 + x]; CHECK(same);
  s.tap(Btn::Bottom); CHECK(!s.shows("paused"));
}
TEST(an_opened_signal_that_vanishes_says_so) { Sim s; s.home(); s.hold(Btn::Top); s.world = [] {}; s.run(40000); CHECK_EQ(s.row(3), "Home"); CHECK(s.shows("gone quiet")); }
TEST(help_shows_for_five_seconds_after_a_tap) { Sim s; s.home(); s.tap(Btn::Bottom); CHECK(s.shows("hold: open")); s.run(5250); CHECK(!s.shows("hold: open")); }
TEST(rests_after_a_minute_and_a_tap_wakes_it) {
  Sim s; s.home(); s.run(58000); CHECK(s.shows("Garage")); s.run(4000); CHECK(!s.shows("Garage")); CHECK(s.shows("2 Wi-Fi")); s.tap(Btn::Bottom); CHECK_EQ(s.row(4).substr(0, 6), "> Home");
}
TEST(opened_signal_and_flock_view_never_rest) {
  Sim s; s.home(); s.hold(Btn::Top); s.run(90000); CHECK(s.shows("dBm")); Sim f; f.home(); for (int i = 0; i < 4; i++) f.tap(Btn::Top); f.run(90000); CHECK(f.shows("listening on ch"));
}
TEST(silent_bt_board_is_reported) { Sim s; s.home(); s.t += 6000; s.app.tick(s.t); CHECK(s.shows("Can't hear")); s.tap(Btn::Top); s.tap(Btn::Top); CHECK(s.shows("Check its two wires")); }
TEST(holding_bottom_switches_off) { Sim s; CHECK(!s.app.wantsOff()); s.hold(Btn::Bottom); CHECK(s.app.wantsOff()); }
TEST(low_battery_screen_can_be_dismissed) { Sim s; s.home(); s.app.battery(5); s.run(500); CHECK(s.shows("Battery 5%")); s.tap(Btn::Top); CHECK(s.shows("Garage")); s.run(5000); CHECK(s.shows("Garage")); }
TEST(empty_battery_switches_off_after_a_while) { Sim s; s.app.battery(0); s.run(5000); CHECK(!s.app.wantsOff()); s.run(30000); CHECK(s.app.wantsOff()); }

// ---- warnings ----
static Sighting tag(Sim& s, Tracker k, int rssi = -67) { Sighting g = s.ble(0xb2, "", rssi); g.addr.b[4] = 7; g.tracker = k; return g; }
TEST(tracker_warns_after_ten_minutes_over_any_view) {
  Sim s; s.world = [&] { s.hear(tag(s, Tracker::Separated)); s.hear(s.wifi(1, "Home", -42)); }; s.run(1000); s.tap(Btn::Top); s.tap(Btn::Top);
  CHECK(s.shows("!tracker? 07:b2")); CHECK(s.shows("possible tracker")); CHECK(!s.shows("near you for")); s.run(9 * 60000, 1000); CHECK(!s.shows("near you for")); s.run(61000, 1000);
  CHECK(s.shows("near you for 10 min")); CHECK(s.has(RD.hi)); s.tap(Btn::Top); CHECK(!s.shows("near you for")); s.run(9 * 60000, 1000); CHECK(!s.shows("near you for"));
}
TEST(tag_with_its_owner_near_never_warns) { Sim s; s.world = [&] { s.hear(tag(s, Tracker::OwnerNear)); }; s.run(20 * 60000, 1000); s.tap(Btn::Top); s.tap(Btn::Top); s.tap(Btn::Top); CHECK(s.shows("owner near")); CHECK(!s.has(RD.hi)); }
TEST(tag_can_be_saved_as_mine_only_when_held_close) {
  Sim s; int a = -67; s.world = [&] { s.hear(tag(s, Tracker::Separated, a)); }; s.run(1000); s.tap(Btn::Top); s.tap(Btn::Top); s.hold(Btn::Top);
  CHECK(s.shows("hold it close to save")); s.tap(Btn::Bottom); CHECK_EQ(s.app.mine().count(), 0); s.tap(Btn::Bottom);
  a = -31; s.run(10000); CHECK(s.shows("bottom: mark as mine")); CHECK(!s.app.takeMineChanged()); s.tap(Btn::Bottom); CHECK_EQ(s.app.mine().count(), 1); CHECK(s.app.takeMineChanged()); CHECK(!s.app.takeMineChanged());
  CHECK(s.shows("my tag 07:b2")); s.run(20 * 60000, 1000); CHECK(!s.shows("near you for")); s.tap(Btn::Bottom); CHECK_EQ(s.app.mine().count(), 0);
}
TEST(attack_warns_with_the_network_name) {
  Sim s; s.home(); s.app.attack(Addr{{2, 0, 0, 0, 0, 1}}, s.t); CHECK(s.shows("possible Wi-Fi attack")); CHECK(s.shows("on Home")); s.tap(Btn::Bottom); CHECK(!s.shows("possible Wi-Fi attack")); CHECK_EQ(s.row(4).substr(0, 6), ">!Home");
  s.app.attack(Addr{{2, 0, 0, 0, 0, 1}}, s.t); CHECK(!s.shows("possible Wi-Fi attack")); s.hold(Btn::Top); CHECK(s.shows("! devices being kicked off?"));
}
static Sighting cam(Sim& s, Clue c, int id = 0xa2) { Sighting g = s.wifi(id, "", -71); g.network = false; g.channel = 0; g.addr.b[4] = 0x9f; g.clue = c; return g; }
TEST(flock_match_warns_once_and_is_listed_for_a_minute) {
  Sim s; s.home(); s.hear(cam(s, Clue::WifiProbe)); CHECK(s.shows("possible Flock camera")); CHECK(s.shows("heard on Wi-Fi, -71")); s.tap(Btn::Top); CHECK(!s.shows("heard on Wi-Fi"));
  s.tap(Btn::Top); CHECK(s.shows("!flock? 9f:a2")); s.hear(cam(s, Clue::WifiProbe)); CHECK(!s.shows("heard on Wi-Fi")); s.run(58000); CHECK(!s.shows("Garage") || s.shows("flock? 9f:a2")); s.tap(Btn::Bottom); s.run(4000); CHECK(!s.shows("flock? 9f:a2"));
}
TEST(weak_flock_match_never_alerts) { Sim s; s.home(); Sighting g = s.wifi(9, "Flock-3A9F1C", -80); s.hear(g); CHECK(!s.has(RD.hi)); for (int i = 0; i < 4; i++) s.tap(Btn::Top); CHECK(s.shows("Flock-3A9F1C")); CHECK(s.shows("weak match")); CHECK(!s.has(RD.hi)); }
TEST(flock_view_shows_matches_without_the_alert_and_keeps_quiet_ones) {
  Sim s; s.home(); for (int i = 0; i < 4; i++) s.tap(Btn::Top); CHECK(s.app.radioMode() == RadioMode::FlockView); s.run(6000); CHECK(s.shows("None heard yet"));
  s.app.listeningOn(11); s.hear(cam(s, Clue::WifiProbe)); CHECK(s.shows("listening on ch 11")); CHECK(s.shows("1 heard")); CHECK(s.shows("strong match, now")); CHECK(!s.shows("heard on Wi-Fi"));
  s.run(130000); CHECK(s.shows("quiet for 2 min")); CHECK(s.shows("it may still be there")); s.tap(Btn::Top); s.run(1000); CHECK(s.app.radioMode() == RadioMode::Normal); s.hear(cam(s, Clue::WifiProbe)); CHECK(!s.shows("heard on Wi-Fi"));
}
TEST(opened_flock_match_shows_its_clue) { Sim s; s.world = [&] { s.hear(cam(s, Clue::WifiProbe)); }; s.run(1000); for (int i = 0; i < 5; i++) s.tap(Btn::Top); s.hold(Btn::Top); CHECK(s.shows("strong match")); CHECK(s.shows("searches for Wi-Fi like one")); s.tap(Btn::Bottom); CHECK(s.shows("paused")); }
TEST(other_warnings_wait_until_the_flock_view_is_left) { Sim s; s.home(); for (int i = 0; i < 4; i++) s.tap(Btn::Top); s.app.attack(Addr{{2, 0, 0, 0, 0, 1}}, s.t); CHECK(!s.shows("possible Wi-Fi attack")); s.tap(Btn::Top); CHECK(s.shows("possible Wi-Fi attack")); }
TEST(resting_hound_turns_red_for_a_warning) { Sim s; s.home(); s.run(65000); CHECK(!s.has(RD.hi)); s.app.attack(Addr{{2, 0, 0, 0, 0, 1}}, s.t); CHECK(s.has(RD.hi)); CHECK(!s.has(BN.hi)); }

// ---- reported cameras (made-up places) ----
#include "make_list.h"
static void fix(Sim& s, double la, double lo, const char* date = "261226") {
  Gps g; char b[96]; double a = fabs(la), o = fabs(lo); snprintf(b, sizeof b, "GPRMC,1,A,%02d%09.6f,N,%03d%09.6f,W,,,%s,,", (int)a, (a - (int)a) * 60, (int)o, (o - (int)o) * 60, date);
  uint8_t x = 0; for (char* p = b; *p; p++) x ^= *p; char e[8]; snprintf(e, 8, "*%02X\n", x); g.feed('$', s.t); for (char* p = b; *p; p++) g.feed(*p, s.t); for (char* p = e; *p; p++) g.feed(*p, s.t);
  CHECK(g.hasFix(s.t)); s.app.place(g, s.t);
}
struct Places { std::vector<uint8_t> f; CameraList l; Places() { std::vector<Cam> v{{40.004, -100, 226, CamKind::Flock}, {40, -100.02, -1, CamKind::Other}, {40.0007, -100, -1, CamKind::Unknown}}; for (int i = 0; i < 6; i++) v.push_back({39.96 - i * .003, -100, 0, CamKind::Flock}); v.push_back({41, -100, 0, CamKind::Flock}); f = packList(v, 20261201); CHECK(l.load(f.data(), f.size())); } };
static void toFlock(Sim& s) { for (int i = 0; i < 4; i++) s.tap(Btn::Top); s.run(5250); }
TEST(reported_cameras_say_what_is_missing) {
  Sim s; s.home(); toFlock(s); CHECK(s.shows("no list yet")); Places p; s.app.cameras(&p.l); s.run(9000); CHECK(s.shows("no GPS found"));
  Gps g; s.app.place(g, s.t); g.feed('$', s.t); for (char c : std::string("GPRMC,1,V,,,,,,,,,*00\n")) g.feed(c, s.t); s.app.place(g, s.t); CHECK(g.connected(s.t)); CHECK(s.shows("finding GPS"));
  fix(s, 45, -100); CHECK(s.shows("None reported within 5 mi")); CHECK(!s.has(RD.hi));
}
TEST(reported_cameras_are_listed_nearest_first_and_never_red) {
  Sim s; Places p; s.app.cameras(&p.l); s.home(); fix(s, 40, -100); CHECK(!s.has(RD.hi)); toFlock(s);
  CHECK(s.shows("9 reported")); CHECK_EQ(s.row(13), "> brand unknown      250 ft N"); CHECK_EQ(s.row(14), "  Flock              0.3 mi N"); CHECK_EQ(s.row(15), "  other brand        1.1 mi W"); CHECK(!s.has(RD.hi)); CHECK(!s.has(RD.mid));
  for (int i = 0; i < 7; i++) s.tap(Btn::Bottom); CHECK_EQ(s.row(17).substr(0, 7), "> Flock"); s.tap(Btn::Bottom); s.tap(Btn::Bottom); CHECK_EQ(s.row(13).substr(0, 7), "> brand");
}
TEST(tapping_goes_through_heard_then_reported) {
  Sim s; Places p; s.app.cameras(&p.l); s.home(); fix(s, 40, -100); s.hear(cam(s, Clue::WifiProbe)); s.tap(Btn::Top); toFlock(s); CHECK(s.shows("1 heard")); CHECK_EQ(s.row(5).substr(0, 14), ">!flock? 9f:a2");
  s.tap(Btn::Bottom); CHECK_EQ(s.row(5).substr(0, 2), " !"); CHECK_EQ(s.row(13)[0], '>'); s.hold(Btn::Top); CHECK(s.shows("brand unknown")); CHECK(s.shows("N of you")); CHECK(!s.shows("it faces")); CHECK(s.shows("list from Dec 1, 2026")); CHECK(s.shows("OpenStreetMap"));
  s.tap(Btn::Bottom); CHECK(s.shows("Flock camera")); CHECK(s.shows("it faces SW")); s.hold(Btn::Top); CHECK_EQ(s.row(14)[0], '>'); for (int i = 0; i < 8; i++) s.tap(Btn::Bottom); CHECK_EQ(s.row(5)[0], '>'); s.hold(Btn::Top); CHECK(s.shows("strong match"));
}
TEST(losing_gps_keeps_the_last_distances) {
  Sim s; Places p; s.app.cameras(&p.l); s.home(); fix(s, 40, -100); toFlock(s); CHECK(s.shows("within 5 mi")); s.run(180000); CHECK(s.shows("GPS lost 3 min ago")); CHECK(s.shows("250 ft")); s.hold(Btn::Top); CHECK(s.shows("GPS lost"));
}
TEST(an_old_list_says_so) { Sim s; Places p; s.app.cameras(&p.l); s.home(); fix(s, 40, -100, "011227"); toFlock(s); CHECK(s.shows("this list is 12 months old")); }

// ---- radar ----
static void turn(Sim& s, float dps, int secs, float h = 0) {
  float a[3] = {0, 1, 0}, g[3] = {0, -dps, 0};
  for (int i = 0; i < secs * 50; i++) { s.t += 20; h += dps * .02f; s.app.motion(a, g, s.t);
    auto lev = [&](float src, int base) { return (int)lround(base + 6 * cos((h - src) * M_PI / 180)); };
    if (i % 100 == 0) s.hear(s.wifi(1, "Home", lev(90, -55))); if (i % 25 == 0) s.hear(s.ble(1, "Watch", lev(180, -60)));
    if (i == 500) s.hear(s.ble(2, "Lamp", -80)); if (i % 5 == 0) { s.app.linkAlive(s.t); s.app.tick(s.t); } }
}
static void still(Sim& s) { float a[3] = {0, 1, 0}, g[3] = {0, 0, 0}; for (int i = 0; i < 150; i++) { s.t += 20; s.app.motion(a, g, s.t); } s.app.tick(s.t); }
TEST(radar_turn_finds_rough_sides) {
  for (float dir : {6.f, -6.f}) {
    Sim s; still(s); s.tap(Btn::Top); s.tap(Btn::Top); s.tap(Btn::Top); CHECK(s.shows("Turn on the spot")); CHECK(s.app.radioMode() == RadioMode::RadarTurn);
    turn(s, dir, 30); CHECK(s.shows("Turn on the spot")); turn(s, dir, 31, dir * 30); CHECK(!s.shows("Turn on the spot")); CHECK(s.app.radioMode() == RadioMode::Normal);
    if (dir > 0) CHECK(s.shows("roughly to your right")); s.tap(Btn::Bottom); CHECK(s.shows("Watch")); CHECK(s.shows("roughly behind you")); s.tap(Btn::Bottom); CHECK(s.shows("Lamp")); CHECK(s.shows("too few readings"));
    s.hold(Btn::Top); CHECK(s.shows("Turn on the spot"));
  }
}
TEST(radar_without_motion_chip_says_so) { Sim s; s.app.motionFound(false); for (int i = 0; i < 3; i++) s.tap(Btn::Top); CHECK(s.shows("No motion chip")); CHECK(s.app.radioMode() == RadioMode::Normal); }
TEST(clock_wrap_is_harmless) { Sim s; s.t = 0xFFFFFFFFu - 20000; s.app.begin(s.t, "8 MB"); s.tap(Btn::Top); s.home(); s.run(40000); CHECK(s.shows("Garage")); s.run(30000); CHECK(!s.shows("Garage")); }
TEST(random_use_never_breaks) {
  Sim s; srand(4); for (int i = 0; i < 40000; i++) { s.t += rand() % 400; int r = rand() % 60; if (r < 2) s.press(r ? Btn::Top : Btn::Bottom, Press::Tap); if (r == 3) s.hold(Btn::Top);
    Sighting g = rand() % 2 ? s.wifi(rand() % 90, "net", -30 - rand() % 70) : s.ble(rand() % 90, "b", -30 - rand() % 70); if (rand() % 20 == 0) g.clue = (Clue)(rand() % 8); if (g.radio == Radio::Ble && rand() % 9 == 0) g.tracker = (Tracker)(rand() % 3);
    s.hear(g); if (rand() % 500 == 0) s.app.attack(g.addr, s.t); float a[3] = {0, 1, 0}, w[3] = {0, -30, 0}; s.app.motion(a, w, s.t); if (rand() % 3) s.app.linkAlive(s.t); s.app.tick(s.t); if (i % 4 == 0) s.app.render(s.c, s.t); }
  CHECK(!s.app.wantsOff());
}
int main() { for (auto& t : tests()) { int b = fails(); t.fn(); printf("%s %s\n", fails() == b ? "ok  " : "FAIL", t.name); } printf("%zu tests, %d failed checks\n", tests().size(), fails()); return fails() != 0; }
