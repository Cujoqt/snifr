// GPS text, the reported camera list and the Bluetooth board's device table. All positions here are made up.
#include "check.h"
#include <cmath>
#include <algorithm>
#include "cameras.h"
#include "devices.h"
#include "gps.h"
using namespace snifr;
static int total;

static std::string nmea(const std::string& body) { uint8_t c = 0; for (char x : body) c ^= x; char t[8]; snprintf(t, 8, "*%02X\r\n", c); return "$" + body + t; }
static void feed(Gps& g, const std::string& s, uint32_t now) { for (char c : s) g.feed(c, now); }

// ---- GPS ----
TEST(gps_reads_a_position) {
  Gps g; CHECK(!g.hasFix(0)); feed(g, nmea("GPRMC,123519.00,A,4807.03800,N,01131.00000,W,022.4,084.4,261226,003.1,W"), 1000);
  CHECK(g.hasFix(1500)); CHECK(fabs(g.lat() - 48.1173) < 1e-5); CHECK(fabs(g.lon() + 11.516667) < 1e-5); CHECK_EQ(g.date(), 20261226u);
}
TEST(gps_south_east_and_other_satellite_systems) { Gps g; feed(g, nmea("GNRMC,1,A,3330.0000,S,15110.5000,E,,,010127,,,A"), 0); CHECK(fabs(g.lat() + 33.5) < 1e-6); CHECK(fabs(g.lon() - 151.175) < 1e-6); }
TEST(gps_says_no_fix_when_searching_or_silent) {
  Gps g; feed(g, nmea("GPRMC,123519,V,,,,,,,261226,,"), 100); CHECK(!g.hasFix(200)); CHECK(g.connected(200)); CHECK(!g.connected(9000));
  feed(g, nmea("GPRMC,123519,A,4807.038,N,01131.000,E,,,261226,,"), 10000); CHECK(g.hasFix(12000)); CHECK(!g.hasFix(21000));
  feed(g, nmea("GPRMC,123519,V,,,,,,,261226,,"), 22000); CHECK(!g.hasFix(22000));
}
TEST(gps_speed_is_found_by_trying_the_common_ones) {
  GpsSpeed s; CHECK_EQ(s.now(), 9600u);
  CHECK(!s.step(false, 1000)); CHECK(!s.step(false, 3900));             // give each speed time to say something
  CHECK(s.step(false, 4100)); CHECK_EQ(s.now(), 38400u);
  CHECK(!s.step(false, 5000)); CHECK(s.step(false, 7200)); CHECK_EQ(s.now(), 115200u);
  CHECK(!s.step(true, 8000)); CHECK(!s.step(true, 90000)); CHECK_EQ(s.now(), 115200u);  // it talks: stay
  CHECK(!s.step(false, 91000)); CHECK_EQ(s.now(), 115200u);             // went quiet a moment ago: wait first
  CHECK(s.step(false, 94000)); CHECK_EQ(s.now(), 57600u);
}
TEST(gps_speed_comes_round_to_the_first_again) {
  GpsSpeed s; uint32_t t = 0; int changes = 0, usual = 0;
  s.step(false, t);
  while (changes < 12) { t += 100; if (s.step(false, t)) { changes++; usual += s.now() == 9600; } CHECK(t < 60000); }
  CHECK(usual >= 2);
}
TEST(gps_ignores_damaged_text) {
  std::string s = nmea("GPRMC,123519,A,4807.038,N,01131.000,E,,,261226,,"); 
  for (size_t i = 1; i < s.size() - 2; i++) { Gps g; std::string t = s; t[i] ^= 2; feed(g, t, 0); CHECK(!g.hasFix(0)); }
  Gps g; for (int i = 0; i < 9000; i++) g.feed((char)(i * 31), 0); feed(g, "\n" + s, 0); CHECK(g.hasFix(0));
  Gps h; feed(h, nmea("GPRMC,1,A,9907.038,N,01131.000,E,,,261226,,"), 0); CHECK(!h.hasFix(0));
}

// ---- camera list ----
#include "make_list.h"
static std::vector<uint8_t> pack(std::vector<Cam> v) { return packList(v, 20261201); }
static double truth(double la, double lo, const Cam& c) { double r = M_PI / 180, a = pow(sin((c.lat - la) * r / 2), 2) + cos(la * r) * cos(c.lat * r) * pow(sin((c.lon - lo) * r / 2), 2); return 2 * 6371008.8 * asin(sqrt(a)); }
TEST(crc_is_the_standard_one) { CHECK_EQ(crc32((const uint8_t*)"123456789", 9), 0xCBF43926u); }
TEST(nearest_cameras_match_a_full_search) {
  std::vector<Cam> v; srand(3); for (int i = 0; i < 20000; i++) v.push_back({30 + rand() % 100000 / 10000.0, -110 + rand() % 100000 / 10000.0, i % 360, (CamKind)(i % 3)});
  auto f = pack(v); CameraList l; CHECK(l.load(f.data(), f.size())); CHECK_EQ(l.count(), 20000); CHECK_EQ(l.date(), 20261201u);
  for (int q = 0; q < 200; q++) {
    double la = 29.95 + rand() % 101000 / 10000.0, lo = -110.05 + rand() % 101000 / 10000.0; std::vector<double> d; for (auto& c : v) d.push_back(truth(la, lo, c)); std::sort(d.begin(), d.end());
    Near n[5]; double range = q % 2 ? 40000 : NEARBY_M; int k = l.nearest(la, lo, range, n, 5, total); int least = 0, most = 0; for (double x : d) { least += x < range * .997; most += x < range * 1.003; } CHECK(total >= least && total <= most); CHECK_EQ(k, total < 5 ? total : 5);
    for (int i = 0; i < k; i++) CHECK(fabs(n[i].meters - d[i]) < 5 + d[i] * 0.003);
  }
  Near n[5]; l.nearest(35, -105, NEARBY_M, n, 5, total); CHECK(l.looked() < 200);  // didn't read the whole list
}
TEST(camera_direction_words) {
  auto f = pack({{40.01, -100, 90, CamKind::Flock}}); CameraList l; CHECK(l.load(f.data(), f.size())); Near n[2]; CHECK_EQ(l.nearest(40, -100, NEARBY_M, n, 2, total), 1);
  CHECK(fabs(n[0].meters - 1112) < 5); CHECK_EQ(std::string(compassWord(n[0].bearing)), "N"); CHECK(n[0].kind == CamKind::Flock); CHECK_EQ(n[0].faces, 90);
  l.nearest(40.01, -100.01, NEARBY_M, n, 1, total); CHECK_EQ(std::string(compassWord(n[0].bearing)), "E"); l.nearest(40.02, -99.99, NEARBY_M, n, 1, total); CHECK_EQ(std::string(compassWord(n[0].bearing)), "SW");
  CHECK_EQ(std::string(compassWord(350)), "N"); CHECK_EQ(std::string(compassWord(45)), "NE");
}
TEST(cameras_across_a_row_edge_are_found) { auto f = pack({{40.0999, -100, -1, CamKind::Unknown}, {40.1001, -100, -1, CamKind::Other}}); CameraList l; l.load(f.data(), f.size()); Near n[4]; CHECK_EQ(l.nearest(40.1, -100, NEARBY_M, n, 4, total), 2); CHECK_EQ(n[0].faces, -1); }
TEST(far_away_cameras_are_not_near) { auto f = pack({{40, -100, -1, CamKind::Flock}}); CameraList l; l.load(f.data(), f.size()); Near n[4]; CHECK_EQ(l.nearest(45, -100, NEARBY_M, n, 4, total), 0); CHECK_EQ(l.nearest(-80, 170, NEARBY_M, n, 4, total), 0); }
TEST(empty_missing_or_damaged_list_is_refused) {
  CameraList l; std::vector<uint8_t> blank(4096, 0xFF); CHECK(!l.load(blank.data(), blank.size())); CHECK_EQ(l.count(), 0); Near n[1]; CHECK_EQ(l.nearest(40, -100, NEARBY_M, n, 1, total), 0);
  auto f = pack({{40, -100, -1, CamKind::Flock}, {41, -101, 5, CamKind::Other}}); for (size_t i = 0; i < f.size(); i++) { if (i >= 28 && i < 64) continue; auto g = f; g[i] ^= 0x10; bool ok = l.load(g.data(), g.size()); CHECK(!ok); }
  for (size_t k = 0; k < f.size(); k++) CHECK(!l.load(f.data(), k)); CHECK(l.load(f.data(), f.size()));
  auto big = f; big.resize(9000, 0xFF); CHECK(l.load(big.data(), big.size()));  // the flash area is larger than the list
}
TEST(list_age_in_days) {
  CHECK_EQ(daysBetween(20261201, 20261226), 25); CHECK_EQ(daysBetween(20240228, 20240301), 2); CHECK_EQ(listAgeDays(20261201, 20270601), 182);
  CHECK_EQ(listAgeDays(20261201, 20070601), 7 * 1024 + daysBetween(20261201, 20070601));  // older GPS chips can report a date 1024 weeks early
  CHECK_EQ(listAgeDays(20261201, 0), -1);
}

// ---- Bluetooth board ----
static Addr A(int i) { return Addr{{1, 2, 3, 4, 5, (uint8_t)i}}; }
TEST(device_table_sends_each_device_at_most_four_times_a_second) {
  DeviceTable d; int n = 0; Sighting s; for (uint32_t t = 0; t < 1000; t += 10) { d.heard(A(1), -50, AdvInfo(), t); while (d.next(s, t)) n++; } CHECK(n >= 3 && n <= 5);
}
TEST(device_table_sends_only_when_heard_again_and_keeps_the_name) {
  DeviceTable d; Sighting s; AdvInfo i; strcpy(i.name, "Watch"); i.tracker = Tracker::Separated; i.clue = Clue::BleName; d.heard(A(1), -50, i, 0); CHECK(d.next(s, 0)); CHECK(!d.next(s, 5000));
  d.heard(A(1), -61, AdvInfo(), 6000); CHECK(d.next(s, 6000)); CHECK_EQ(std::string(s.name), "Watch"); CHECK_EQ(s.rssi, -61); CHECK(s.tracker == Tracker::Separated); CHECK(s.clue == Clue::BleName); CHECK(s.radio == Radio::Ble);
}
TEST(device_table_overflow_drops_the_longest_silent) {
  DeviceTable d; Sighting s; for (int i = 0; i < 200; i++) { d.heard(A(i), -50, AdvInfo(), i); while (d.next(s, i)) {} } AdvInfo n; d.heard(A(199), -40, n, 1000); CHECK(d.next(s, 1000)); CHECK(s.addr == A(199));
}
int main() { for (auto& t : tests()) { int b = fails(); t.fn(); printf("%s %s\n", fails() == b ? "ok  " : "FAIL", t.name); } printf("%zu tests, %d failed checks\n", tests().size(), fails()); return fails() != 0; }
