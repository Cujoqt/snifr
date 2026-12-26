// Ties it all together: what is on screen, what the buttons do, and when to warn.
// The board code feeds it sightings, button presses, motion and battery, and asks it to draw.
#pragma once
#include "attack.h"
#include "button.h"
#include "cameras.h"
#include "frames.h"
#include "gps.h"
#include "link.h"
#include "mine.h"
#include "planner.h"
#include "radar.h"
#include "screens.h"
#include "signals.h"
#include "trackers.h"

namespace snifr {

enum class Btn : uint8_t { Top, Bottom };  // BOOT and PWR

constexpr uint32_t HELP_MS = 5000, REST_AFTER_MS = 60000, SWEEP_MS = 4000, ATTACK_MARK_MS = 60000;
constexpr int SAVE_LEVEL = -45, HERE_LEVEL = -40;  // first guesses, tune on the real board
constexpr int RADAR_PER_RADIO = 12;                // strongest signals shown per radio
constexpr int REPORTS_MAX = 50;                    // nearest reported cameras you can step through
constexpr int OLD_LIST_DAYS = 180;

class App {
 public:
  void begin(uint32_t now, const char* memory);
  void hear(Sighting s, uint32_t now, uint32_t heardAt);
  void attack(const Addr& router, uint32_t now);
  void linkAlive(uint32_t now) { linkAt_ = now; linkEver_ = true; }
  void motionFound(bool yes) { motion_ = yes; }
  void motion(const float accel[3], const float gyroDps[3], uint32_t now);
  void battery(int percent) { battery_ = percent; }
  void listeningOn(int channel) { channel_ = channel; }
  void cameras(const CameraList* l) { cams_ = l; }
  void place(const Gps& g, uint32_t now);  // call about once a second; the position is not kept
  void press(Btn b, Press p, uint32_t now);
  void tick(uint32_t now);
  void render(Canvas& c, uint32_t now);

  RadioMode radioMode() const;
  uint16_t channelsInUse() const { return list_.channelsInUse(); }
  bool wantsOff() const { return off_; }
  bool resting() const { return resting_; }
  MineList& mine() { return mine_; }
  bool takeMineChanged() { bool m = mineChanged_; mineChanged_ = false; return m; }

 private:
  enum class Warn : uint8_t { Tracker, Attack, Flock };
  struct Warning { Warn kind; char detail[25]; };
  enum class Turn : uint8_t { None, Turning, Done };
  struct Heard { Radio radio; Addr addr; Direction dir; };
  struct Mark { Addr addr; uint32_t at; bool used; };

  SignalList list_;
  TrackerWatch watch_;
  QuietList flockQuiet_, attackQuiet_;
  MineList mine_;
  bool mineChanged_ = false, off_ = false;

  Tab view_ = Tab::Both;
  bool booting_ = false, resting_ = false, lowShown_ = false;
  uint32_t bootAt_ = 0, revealUntil_ = 0, lastPress_ = 0, helpUntil_ = 0;
  const char* memory_ = "";
  uint32_t selId_ = 0;     // 0 = whatever is on top
  int selPos_ = 0;

  bool open_ = false, paused_ = false;
  Signal opened_;          // the newest copy, kept even if the row is dropped
  Detail frozen_;
  uint32_t pausedAt_ = 0;

  Warning queue_[4];
  int queued_ = 0;
  Mark attacked_[8] = {};

  uint32_t linkAt_ = 0;
  bool linkEver_ = false, motion_ = false;
  int battery_ = -1, lowSeen_ = 101, channel_ = 6;
  uint32_t emptySince_ = 0;
  bool empty_ = false;

  Turn turn_ = Turn::None;
  TurnMeter meter_;
  Heard heard_[2 * LIST_MAX];
  int heardN_ = 0;
  static constexpr int TRACK = 64;  // recent headings, because a Wi-Fi scan reports a moment late
  struct { uint32_t at; float heading; } track_[TRACK];
  int trackN_ = 0;
  uint32_t doneAt_ = 0;
  Blip blips_[2 * RADAR_PER_RADIO];
  char blipName_[2 * RADAR_PER_RADIO][16];
  const char* blipNote_[2 * RADAR_PER_RADIO];
  int blipN_ = 0, blipSel_ = 0;

  // Reported cameras, shown in the Flock view under the ones heard.
  const CameraList* cams_ = nullptr;
  Near near_[REPORTS_MAX];
  int nearN_ = 0, nearTotal_ = 0, listAge_ = -1;
  bool placed_ = false, gpsTalks_ = false, gpsEver_ = false;
  uint32_t placedAt_ = 0;
  bool onReport_ = false, openReport_ = false;  // the chosen row is a reported camera; it is open
  Near report_{};

  int reportIndex() const;
  void flockStep(const Signal** rows, int n);
  void renderFlock(Canvas& c, uint32_t now, const Signal** rows, int n, int sel);
  void renderReport(Canvas& c, uint32_t now);

  bool linkLost(uint32_t now) const;
  bool isAttacked(const Addr& a, uint32_t now) const;
  bool isMine(const Signal& s) const { return s.tracker != Tracker::None && mine_.has(s.addr); }
  void warn(Warn k, const char* detail);
  bool warningShown() const;
  void label(const Signal& s, bool flockView, char* out, size_t cap) const;
  int visible(const Signal** out, uint32_t now) const;
  int selected(const Signal** rows, int n) const;
  Row makeRow(const Signal& s, bool sel, uint32_t now) const;
  void go(Tab t, uint32_t now);
  void startTurn();
  void finishTurn(uint32_t now);
  void collectBlips(bool final);
  float headingAt(uint32_t t) const;
  void makeDetail(Detail& d, uint32_t now) const;
  void renderView(Canvas& c, uint32_t now);
};

}  // namespace snifr
