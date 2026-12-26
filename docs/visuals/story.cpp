// Runs Snifr's real code with a made-up world and saves what its screen shows, frame by frame, for the 3D pictures.
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>
#include "../../test_host/make_list.h"
#include "app.h"
using namespace snifr;

static const int FPS = 12;
static uint16_t px[SCREEN_W * SCREEN_H];

struct Story {
  App app; Canvas c{px}; uint32_t t = 1000; FILE *raw, *js; int frames = 0;
  Story(const std::string& dir, const char* name) {
    raw = fopen((dir + "/" + name + ".raw").c_str(), "wb"); js = fopen((dir + "/" + name + ".json").c_str(), "w"); fprintf(js, "[");
    app.begin(t, "8 MB"); app.battery(82); app.motionFound(true); app.linkAlive(t); tap(Btn::Top);
  }
  ~Story() { fprintf(js, "]"); fclose(js); fclose(raw); }
  void tap(Btn b) { app.press(b, Press::Tap, t); }
  void view(int n) { while (n--) tap(Btn::Top); }
  void still(int ms) { float a[3] = {0, 1, 0}, g[3] = {0, 0, 0}; for (int i = 0; i < ms; i += 20) { t += 20; app.motion(a, g, t); app.linkAlive(t); app.tick(t); } }
  void shot(const std::string& extra = "") { app.render(c, t); fwrite(px, 1, sizeof px, raw); fprintf(js, "%s{\"n\":%d%s}", frames ? "," : "", frames, extra.c_str()); frames++; }
};
static Sighting make(Radio r, int id, const char* name, int rssi, int channel = 6, bool locked = true) {
  Sighting s; s.radio = r; s.network = r == Radio::Wifi && name[0]; s.addr = Addr{{2, 0, 0, 0, 7, (uint8_t)id}}; s.channel = r == Radio::Wifi ? channel : 0; s.locked = locked; s.rssi = rssi; snprintf(s.name, sizeof s.name, "%s", name); return s;
}
static void gps(App& app, uint32_t t, double lat, double lon) {
  Gps g; char b[120]; auto part = [](double v) { v = fabs(v); return (int)v * 100 + (v - (int)v) * 60; };
  int n = snprintf(b, sizeof b, "GNRMC,1,A,%.5f,%c,%.5f,%c,,,261226,,,A", part(lat), lat < 0 ? 'S' : 'N', part(lon), lon < 0 ? 'W' : 'E'); uint8_t x = 0; for (int i = 0; i < n; i++) x ^= b[i];
  char line[140]; snprintf(line, sizeof line, "$%s*%02X\r\n", b, x); for (char* p = line; *p; p++) g.feed(*p, t); app.place(g, t);
}

// Signals arrive one after another; the last one looks like a Flock camera, so the warning comes up.
static void arrive(const std::string& dir) {
  Story s(dir, "arrive"); s.still(6000);
  struct E { float at; Sighting g; }; Sighting cam = make(Radio::Wifi, 0xa2, "", -70); cam.addr.b[4] = 0x9f; cam.clue = Clue::WifiProbe;
  std::vector<E> ev{{1.0f, make(Radio::Wifi, 1, "Home", -42)}, {1.6f, make(Radio::Ble, 11, "Watch", -48)}, {2.2f, make(Radio::Wifi, 2, "Kitchen TV", -66)}, {2.8f, make(Radio::Ble, 12, "Earbuds", -53)}, {3.4f, make(Radio::Wifi, 3, "Garage", -55, 1)}, {4.0f, make(Radio::Ble, 13, "Bike light", -79)}, {4.6f, make(Radio::Wifi, 4, "Blue Door Cafe", -78, 1, false)}, {5.2f, make(Radio::Ble, 14, "Keyboard", -60)}, {6.2f, cam}};
  size_t k = 0;
  for (int f = 0; f < 9 * FPS; f++) {
    float at = f / (float)FPS; while (k < ev.size() && ev[k].at <= at) { s.app.hear(ev[k].g, s.t, s.t); k++; }
    char x[40]; snprintf(x, sizeof x, ",\"heard\":%zu", k); s.shot(x); s.still(1000 / FPS / 20 * 20);
  }
}
// The slow turn. The body takes about 12 dB off whatever is behind it.
struct Src { int id; Radio r; const char* name; float at; int base; };
static const Src SRC[] = {{1, Radio::Wifi, "Home", 55, -48}, {11, Radio::Ble, "Watch", 205, -54}, {2, Radio::Wifi, "Garage", 310, -62}, {12, Radio::Ble, "Earbuds", 130, -66}};
static int level(const Src& s, float h) { return (int)lround(s.base + 6 * cos((h - s.at) * M_PI / 180)); }
static void turning(const std::string& dir) {
  Story s(dir, "turn"); s.view(3); s.still(3000); const int N = 96; const float SECS = 60, dps = 6; float h = 0; int step = 0;
  auto levels = [&](float head) { char x[120]; int n = snprintf(x, sizeof x, ",\"heading\":%.1f,\"rssi\":[", head); for (auto& r : SRC) n += snprintf(x + n, sizeof x - n, "%s%d", &r == SRC ? "" : ",", level(r, head)); return std::string(x) + "]"; };
  for (int f = 0; f < N; f++) {
    s.shot(levels(h)); float a[3] = {0, 1, 0}, g[3] = {0, -dps, 0};
    for (int i = 0, n = (int)((SECS + .6f) * 50 / N); i < n; i++, step++) {
      s.t += 20; h += dps * .02f; s.app.motion(a, g, s.t);
      if (step % 100 == 0) for (auto& r : SRC) if (r.r == Radio::Wifi) s.app.hear(make(r.r, r.id, r.name, level(r, h)), s.t, s.t);
      if (step % 25 == 12) for (auto& r : SRC) if (r.r == Radio::Ble) s.app.hear(make(r.r, r.id, r.name, level(r, h)), s.t, s.t);
      if (step % 5 == 0) { s.app.linkAlive(s.t); s.app.tick(s.t); }
    }
  }
  for (int i = 0; i < 100 && s.app.radioMode() == RadioMode::RadarTurn; i++) { float a[3] = {0, 1, 0}, g[3] = {0, -dps, 0}; for (int k = 0; k < 5; k++) { s.t += 20; h += dps * .02f; s.app.motion(a, g, s.t); } s.app.linkAlive(s.t); s.app.tick(s.t); }
  for (int f = 0; f < 4 * FPS; f++) { s.shot(levels(360)); s.still(80); }
}
// Heard cameras and reported ones, side by side in the Flock view. The place and the list are invented.
static void flock(const std::string& dir) {
  Story s(dir, "flock"); std::vector<Cam> v{{40.0016, -100.0009, 226, CamKind::Flock}, {39.9958, -100.0058, 40, CamKind::Flock}, {40.0090, -99.9895, -1, CamKind::Unknown}, {39.9820, -99.9780, 90, CamKind::Other}, {40.0300, -100.0290, 180, CamKind::Flock}};
  auto file = packList(v, 20261201); CameraList l; l.load(file.data(), file.size()); s.app.cameras(&l); gps(s.app, s.t, 40, -100); s.view(4); s.still(6000);
  Sighting cam = make(Radio::Wifi, 0xa2, "", -70, 11); cam.addr.b[4] = 0x9f; cam.clue = Clue::WifiProbe;
  for (int f = 0; f < 7 * FPS; f++) {
    if (f % FPS == 0) gps(s.app, s.t, 40, -100);
    int ch[] = {11, 6, 1}, hop = ch[(f / 3) % 3]; s.app.listeningOn(hop); bool hit = f == 2 * FPS || f == 4 * FPS; if (hit) s.app.hear(cam, s.t, s.t);
    char x[60]; snprintf(x, sizeof x, ",\"channel\":%d,\"hit\":%d", hop, hit); s.shot(x); s.still(80);
  }
}
// One still of each view for the row of screens.
static void views(const std::string& dir) {
  Story s(dir, "views"); std::vector<Cam> v{{40.0016, -100.0009, 226, CamKind::Flock}, {39.9958, -100.0058, 40, CamKind::Flock}, {40.0090, -99.9895, -1, CamKind::Unknown}}; auto file = packList(v, 20261201); CameraList l; l.load(file.data(), file.size()); s.app.cameras(&l);
  auto world = [&] { const char* w[] = {"Home", "Garage", "Printer", "Kitchen TV", "Blue Door Cafe", "Guest", "Attic"}; int wr[] = {-42, -55, -61, -66, -78, -84, -88}, wc[] = {6, 1, 11, 6, 1, 11, 9}; for (int i = 0; i < 7; i++) s.app.hear(make(Radio::Wifi, i + 1, w[i], wr[i], wc[i], i != 2 && i != 4 && i != 5), s.t, s.t);
    const char* b[] = {"Watch", "Earbuds", "Keyboard", "Thermometer", "Bike light"}; int br[] = {-48, -53, -60, -72, -79}; for (int i = 0; i < 5; i++) s.app.hear(make(Radio::Ble, i + 11, b[i], br[i]), s.t, s.t); };
  world(); s.still(6000); world(); gps(s.app, s.t, 40, -100); s.shot(); s.tap(Btn::Top); s.still(5200); world(); s.shot(); s.tap(Btn::Top); s.still(5200); world(); s.shot();
}
int main(int, char** a) { arrive(a[1]); turning(a[1]); flock(a[1]); views(a[1]); }
