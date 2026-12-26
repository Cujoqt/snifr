// Draws every approved screen with the design's example values. tools/compare.py checks them against the design.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "screens.h"
using namespace snifr;
static uint16_t px[SCREEN_W * SCREEN_H];
static Canvas c(px);
static std::string dir;
static void save(const std::string& n) { FILE* f = fopen((dir + "/" + n + ".565").c_str(), "wb"); if (!f) exit(2); fwrite(px, 2, SCREEN_W * SCREEN_H, f); fclose(f); }
static Row R(const char* n, int d, const char* note = "", bool red = false, bool bang = false) { Row r; strcpy(r.name, n); r.rssi = d; strcpy(r.note, note); r.noteRed = red; r.bang = bang; return r; }
typedef std::vector<Row> V;
static V WL() { return {R("Home", -42), R("Garage", -55), R("Printer", -61), R("Kitchen TV", -66), R("(hidden)", -71), R("Blue Door Cafe", -78), R("Guest", -84)}; }
static V BL() { return {R("Watch", -48), R("Earbuds", -53), R("Keyboard", -60), R("a4:c1:38:5e:07:b2", -67), R("Thermometer", -72), R("Bike light", -79), R("7f:02:9d:e1:44:c8", -85)}; }
static V TAGS() { return {R("Watch", -48), R("my tag 1c:9e", -51, "mine"), R("Keyboard", -60), R("tracker? 07:b2", -67, "possible tracker", true, true), R("Thermometer", -72), R("tracker? c4:30", -79, "owner near"), R("7f:02:9d:e1:44:c8", -85)}; }
static void both(V w, V b, int reveal = 99) { drawBoth(c, 82, 8, w.data(), 5, 12, b.data(), 5, 0, false, reveal); }
static Detail D(Radio r, const char* name, const char* info, int v, const char* trend, std::vector<int> h) { Detail d; d.radio = r; d.tab = r == Radio::Wifi ? Tab::Wifi : Tab::Bt; strcpy(d.name, name); strcpy(d.info, info); d.rssi = v; d.trend = trend; for (int i = 0; i < 30; i++) d.hist[i] = h[i]; return d; }

int main(int, char** a) {
  dir = a[1];
  both(WL(), BL()); save("Both");
  drawHints(c, "Wi-Fi", "open", "next", "off"); save("Hints");
  V w = WL(); strcpy(w[0].note, "channel 6, locked"); drawList(c, Radio::Wifi, 82, 8, w.data(), 7, 0); save("WifiList");
  V b = BL(); strcpy(b[2].note, "heard 2 s ago"); drawList(c, Radio::Ble, 82, 12, b.data(), 7, 2); save("BtList");
  w[0] = R("Home", -42, "devices kicked off?", true, true); drawList(c, Radio::Wifi, 82, 8, w.data(), 7, 0); drawWarning(c, "possible Wi-Fi attack", "on Home"); save("WarnAttack");
  V t = TAGS(); drawList(c, Radio::Ble, 82, 12, t.data(), 7, 3); save("TrackerList");
  both(WL(), TAGS()); drawWarning(c, "possible tracker", "near you for 10 min"); save("WarnTracker");
  V fw = WL(); fw[4] = R("flock? 9f:a2", -71, "possible Flock camera", true, true); both(fw, BL()); drawWarning(c, "possible Flock camera", "heard on Wi-Fi, -71"); save("FlockWarn");
  drawList(c, Radio::Wifi, 82, 8, fw.data(), 7, 4); save("FlockList");
  drawEmpty(c, Radio::Wifi, 82); save("Empty"); drawLost(c, 82); save("NoLink"); drawLowBattery(c, 5); save("LowBattery");
  drawIdle(c, false, 8, 12, 82); save("Idle"); drawIdle(c, true, 8, 12, 82); drawWarning(c, "possible tracker", "near you for 10 min"); save("WarnIdle");
  drawIdle(c, true, 8, 12, 82); drawWarning(c, "possible Flock camera", "heard on Wi-Fi, -71"); save("FlockIdle");

  std::vector<int> hw{-71,-70,-72,-69,-70,-68,-69,-67,-66,-68,-65,-63,-64,-62,-63,-60,-61,-58,-59,-57,-58,-55,-54,-55,-52,-51,-49,-46,-44,-42};
  Detail d = D(Radio::Wifi, "Home", "channel 6, locked", -42, "getting warmer", hw); drawDetail(c, 82, d); save("WifiSignal");
  d.pausedFor = 12; drawDetail(c, 82, d); save("Paused"); d.pausedFor = -1; strcpy(d.flag, "! devices being kicked off?"); drawDetail(c, 82, d); save("AttackSignal");
  d = D(Radio::Ble, "Watch", "c8:3f:26:0a:91:5d", -67, "getting colder", {-50,-49,-51,-48,-50,-49,-48,-50,-52,-51,-53,-52,-54,-53,-55,-54,-56,-55,-57,-56,-58,-57,-59,-58,-59,-60,-62,-64,-66,-67}); drawDetail(c, 82, d); save("BtSignal");
  d = D(Radio::Ble, "tracker? 07:b2", "a4:c1:38:5e:07:b2", -67, "about the same", {-66,-67,-65,-66,-68,-67,-66,-67,-65,-66,-67,-68,-66,-65,-66,-67,-66,-68,-67,-66,-65,-67,-66,-67,-68,-66,-67,-66,-68,-67});
  strcpy(d.flag, "! possible tracker, 10 min"); strcpy(d.foot2, "yours? hold it close to save"); drawDetail(c, 82, d); save("TrackerSignal");
  d = D(Radio::Ble, "tracker? 07:b2", "a4:c1:38:5e:07:b2", -31, "right here", {-67,-66,-68,-66,-67,-65,-66,-64,-65,-63,-64,-61,-62,-59,-60,-57,-55,-56,-52,-50,-47,-45,-43,-42,-41,-41,-40,-41,-40,-40});
  strcpy(d.flag, "! possible tracker, 10 min"); strcpy(d.foot2, "yours? bottom: mark as mine"); d.foot2Bright = true; drawDetail(c, 82, d); save("TrackerNear");
  d = D(Radio::Ble, "my tag 07:b2", "a4:c1:38:5e:07:b2", -31, "right here", {-42,-41,-41,-40,-41,-40,-40,-41,-40,-41,-40,-40,-41,-40,-41,-41,-40,-41,-40,-40,-41,-40,-41,-40,-40,-41,-40,-41,-40,-40});
  strcpy(d.flag, "mine until its address changes"); d.flagRed = false; strcpy(d.foot2, "bottom: not mine"); drawDetail(c, 82, d); save("TrackerMine");
  d = D(Radio::Wifi, "flock? 9f:a2", "heard on Wi-Fi, 2 s ago", -71, "about the same", {-73,-73,-72,-73,-71,-72,-72,-71,-73,-72,-71,-72,-70,-71,-72,-71,-71,-72,-70,-71,-72,-71,-70,-71,-72,-71,-70,-71,-72,-71});
  d.tab = Tab::Flock; strcpy(d.flag, "! possible Flock camera"); strcpy(d.foot1, "strong match"); strcpy(d.foot2, "searches for Wi-Fi like one"); drawDetail(c, 82, d); save("FlockSignal");

  FlockRow m1{"flock? 9f:a2", Radio::Wifi, -71, 0, true, false}, m2{"flock? 41:0c", Radio::Ble, -64, 3000, true, false}, m3{"Flock-3A9F1C", Radio::Wifi, -80, 8000, false, false}, m4{"flock? 7d:e8", Radio::Wifi, -80, 125000, true, true};
  auto page = [&](const char* n, std::vector<FlockRow> h, int ch, bool rep = false, const char* a = NOTE_NONE[0], const char* b = NOTE_NONE[1]) {
    static ReportRow R[] = {{"Flock", "0.3 mi", "NE"}, {"Flock", "0.8 mi", "W"}, {"other brand", "1.1 mi", "S"}, {"Flock", "1.9 mi", "NW"}, {"brand unknown", "2.4 mi", "E"}};
    FlockPage p; p.battery = 82; p.channel = ch; p.heard = h.data(); p.nHeard = p.totalHeard = h.size(); p.selHeard = h.empty() ? -1 : 0; p.note1 = a; p.note2 = b;
    if (rep) { p.reported = R; p.nReported = 5; p.totalReported = 14; p.selReported = h.empty() ? 0 : -1; }
    drawFlock(c, p); save(n); };
  page("FlockNone", {}, 6); page("FlockOne", {m1}, 6); page("FlockMany", {m2, m1, m3, m4}, 11); page("FlockQuiet", {m4}, 1); page("FlockReported", {m1, m3}, 6, true); page("ReportedOnly", {}, 11, true);
  page("FindingGps", {}, 1, false, NOTE_FINDING[0], NOTE_FINDING[1]); page("NoList", {}, 6, false, NOTE_NO_LIST[0], NOTE_NO_LIST[1]);
  drawReported(c, 82, {"Flock camera", "0.3", "mi", "NE", "straight line", "SW", "Dec 26, 2026"}); save("ReportedOpen");

  BootInfo bi{"8 MB", "on the wire", true, 82, 8, 12};
  for (int i = 0; i < 180; i++) { double t = i / 15.0; if (t < BOOT_LIST_AT) drawBoot(c, t, bi); else both(WL(), BL(), (int)((t - BOOT_LIST_AT) * 14) + 1); char n[24]; snprintf(n, sizeof n, "boot%03d", i); save(n); }

  struct { const char* n; int d; float a; } S[] = {{"Home",-42,300},{"Garage",-55,215},{"Printer",-61,20},{"Kitchen TV",-66,78},{"(hidden)",-71,152},{"Blue Door Cafe",-78,122},{"Guest",-84,335},{"Attic",-88,196},{"Watch",-48,180},{"Earbuds",-53,50},{"Keyboard",-60,262},{"a4:c1:38:5e:07:b2",-67,285},{"Thermometer",-72,310},{"Bike light",-79,235},{"7f:02:9d:e1:44:c8",-85,100},{"Speaker",-75,28},{"Tag",-77,165},{"Lamp",-81,350},{"Scale",-83,-1},{"Toothbrush",-87,-1}};
  Blip bl[20]; for (int i = 0; i < 20; i++) bl[i] = {i < 8 ? Radio::Wifi : Radio::Ble, S[i].d, S[i].a >= 0, S[i].a};
  for (int i = 0; i < 270; i += 3) {
    float t = i / 15.f; RadarView v; v.battery = 82; v.blips = bl; v.n = 20; v.turning = t < 6; v.arm = v.turning ? t / 6 * 360 : (t - 6) / 4 * 360;
    v.sel = t < 10 ? 3 : t < 14 ? 8 : 18; v.name = S[v.sel].n; v.note = v.sel == 3 ? "roughly to your right" : v.sel == 8 ? "roughly behind you" : "too few readings to tell";
    drawRadar(c, v); char n[24]; snprintf(n, sizeof n, "scope%03d", i); save(n);
  }
}
