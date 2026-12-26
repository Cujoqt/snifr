// Draws each screen from plain values. Nothing here knows about radios or buttons.
#pragma once
#include "canvas.h"
#include "signals.h"

namespace snifr {

enum class Tab : uint8_t { Both, Wifi, Bt, Radar, Flock };

struct Row {
  char name[NAME_MAX_LEN + 1] = {};
  int rssi = -100;
  bool bang = false;      // red "!"
  char note[28] = {};     // the line under it, empty for none
  bool noteRed = false;
};

void drawHeader(Canvas& c, Tab on, int battery);  // battery -1 = unknown
void drawList(Canvas& c, Radio r, int battery, int total, const Row* rows, int n, int sel);
// Both view. sel counts Wi-Fi rows first. reveal: how many rows to show so far (end of the boot-up).
void drawBoth(Canvas& c, int battery, int wifiTotal, const Row* wifi, int nw, int btTotal, const Row* bt, int nb, int sel, bool btLost, int reveal = 99);
void drawHints(Canvas& c, const char* topTap, const char* topHold, const char* bottomTap, const char* bottomHold);
void drawWarning(Canvas& c, const char* what, const char* detail);
void drawEmpty(Canvas& c, Radio r, int battery);
void drawLost(Canvas& c, int battery);
void drawLowBattery(Canvas& c, int percent);
void drawIdle(Canvas& c, bool alert, int wifi, int bt, int battery);

struct Detail {
  Tab tab = Tab::Wifi;
  Radio radio = Radio::Wifi;
  char name[NAME_MAX_LEN + 1] = {};
  char info[31] = {};
  char flag[31] = {};     // line under the info, empty for none
  bool flagRed = true;
  int rssi = -100;
  const char* trend = "";
  int pausedFor = -1;     // seconds, or -1 when live
  int8_t hist[HISTORY];
  char foot1[31] = {}, foot2[31] = {};
  bool foot2Bright = false;
};
void drawDetail(Canvas& c, int battery, const Detail& d);

struct FlockRow { char name[NAME_MAX_LEN + 1]; Radio radio; int rssi; uint32_t ago; bool strong, quiet; };
constexpr int FLOCK_ROWS = 4;
constexpr int FLOCK_ROWS_SPLIT = 2, REPORT_ROWS = 5;  // when the page also lists reported cameras
struct ReportRow { const char* brand; char distance[10]; const char* way; };
struct FlockPage {
  int battery = -1, channel = 6;
  const FlockRow* heard = nullptr;   // the ones on screen
  int nHeard = 0, totalHeard = 0, selHeard = -1;
  const ReportRow* reported = nullptr;
  int nReported = 0, totalReported = 0, selReported = -1;
  const char* where = "within 5 mi";
  const char* foot = "reports can be old or missing";
  const char *note1 = "", *note2 = "";  // shown when there are no reported cameras to list
};
void drawFlock(Canvas& c, const FlockPage& p);
constexpr const char* NOTE_NONE[2] = {"None reported within 5 mi", "Reports can be missing."};
constexpr const char* NOTE_FINDING[2] = {"Reported: finding GPS", "Can take minutes, outdoors."};
constexpr const char* NOTE_NO_GPS[2] = {"Reported: no GPS found", "Check its wires."};
constexpr const char* NOTE_NO_LIST[2] = {"Reported: no list yet", "Load one over USB."};

struct Reported { const char* title; const char* number; const char* unit; const char* way; const char* line2; const char* faces; const char* listDate; };
void drawReported(Canvas& c, int battery, const Reported& r);  // one reported camera, opened

struct BootInfo { const char* memory; const char* btText; bool btOk; int battery; int wifi, bt; };
constexpr double BOOT_LIST_AT = 9.6, BOOT_END = 12.0;  // the list appears, then everything is shown
void drawBoot(Canvas& c, double t, const BootInfo& b);  // t in seconds, up to BOOT_LIST_AT

struct Blip { Radio radio; int rssi; bool known; float angle; };
struct RadarView {
  int battery = -1;
  bool turning = true;
  float arm = 0;          // while turning: how far you have turned; after: the sweep. Degrees.
  const Blip* blips = nullptr;
  int n = 0, sel = -1;
  const char* name = "";
  const char* note = "";
};
void drawRadar(Canvas& c, const RadarView& v);
void drawNoMotionChip(Canvas& c, int battery);

void shortName(const char* in, char out[16]);
void agoText(uint32_t ms, char* out, size_t cap);  // "now", "3 s ago", "2 min ago"
void drawDog(Canvas& c, int x, int y, Color col, char eye = 'o', char nose = '@');

}  // namespace snifr
