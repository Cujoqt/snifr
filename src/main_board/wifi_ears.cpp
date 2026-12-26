#include "wifi_ears.h"
#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <freertos/queue.h>

using namespace snifr;

static const int CHANNEL_MS = 120;     // per channel; routers announce themselves about every 102 ms
static const int SCAN_CHANNELS = 13;
static const uint32_t SCAN_LIMIT_MS = 8000;

struct Overheard { Addr addr; int8_t rssi; Clue clue; };
static QueueHandle_t overheard;
static AttackCounter kicks;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

// Runs for every management frame heard. It looks, counts, and lets the frame go: nothing in it is kept.
static void onFrame(void* buf, wifi_promiscuous_pkt_type_t type) {
  if (type != WIFI_PKT_MGMT) return;
  const auto* p = static_cast<const wifi_promiscuous_pkt_t*>(buf);
  if (p->rx_ctrl.rx_state != 0 || p->rx_ctrl.sig_len < 28) return;  // damaged, or too short
  FrameInfo f = inspectFrame(p->payload, p->rx_ctrl.sig_len - 4);
  if (f.kind == FrameKind::KickOff) {
    portENTER_CRITICAL(&lock);
    kicks.add(f.addr);
    portEXIT_CRITICAL(&lock);
  } else if (f.kind == FrameKind::Flock) {
    Overheard o{f.addr, (int8_t)p->rx_ctrl.rssi, f.clue};
    xQueueSend(overheard, &o, 0);
  }
}

void WifiEars::begin() {
  overheard = xQueueCreate(32, sizeof(Overheard));
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);
  WiFi.disconnect();
  WiFi.setSleep(false);
  wifi_promiscuous_filter_t only = {};
  only.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT;
  esp_wifi_set_promiscuous_filter(&only);
  esp_wifi_set_promiscuous_rx_cb(onFrame);
}

void WifiEars::start(App& app, uint32_t now) {
  mode_ = app.radioMode();
  job_ = planner_.next(mode_, app.channelsInUse());
  startedAt_ = now;
  if (job_.scan) {
    esp_wifi_set_promiscuous(false);
    WiFi.scanDelete();
    // In the background, with hidden networks, receive-only ("passive").
    bool ok = WiFi.scanNetworks(true, true, true, CHANNEL_MS) == WIFI_SCAN_RUNNING;
    doing_ = ok ? Doing::Scanning : Doing::Nothing;
  } else {
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(job_.channel, WIFI_SECOND_CHAN_NONE);
    app.listeningOn(job_.channel);
    doing_ = Doing::Listening;
  }
}

void WifiEars::takeNetworks(App& app, uint32_t now) {
  int n = WiFi.scanComplete();
  for (int i = 0; i < n; i++) {
    Sighting s;
    const uint8_t* id = WiFi.BSSID(i);
    if (!id) continue;
    memcpy(s.addr.b, id, 6);
    String name = WiFi.SSID(i);
    plainName(name.c_str(), name.length(), s.name, sizeof s.name);
    s.radio = Radio::Wifi;
    s.network = true;
    s.rssi = (int8_t)constrain(WiFi.RSSI(i), -127, 0);
    s.channel = (uint8_t)WiFi.channel(i);
    s.locked = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
    // Results come all at once at the end, so work out when this channel was heard. The radar needs that.
    uint32_t ago = (SCAN_CHANNELS - constrain((int)s.channel, 1, SCAN_CHANNELS)) * CHANNEL_MS + CHANNEL_MS / 2;
    app.hear(s, now, now - ago);
  }
  WiFi.scanDelete();
}

void WifiEars::takeOverheard(App& app, uint32_t now) {
  Overheard o;
  while (xQueueReceive(overheard, &o, 0) == pdTRUE) {
    Sighting s;
    s.radio = Radio::Wifi;
    s.addr = o.addr;
    s.rssi = o.rssi;
    s.clue = o.clue;
    app.hear(s, now, now);
  }
}

void WifiEars::step(App& app, uint32_t now) {
  takeOverheard(app, now);
  if (doing_ == Doing::Scanning) {
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING && since(now, startedAt_) < SCAN_LIMIT_MS) return;
    if (n >= 0) takeNetworks(app, now);
  } else if (doing_ == Doing::Listening) {
    if (since(now, startedAt_) < job_.ms && app.radioMode() == mode_) return;
    Addr router;
    portENTER_CRITICAL(&lock);
    bool attack = kicks.finish(router);
    portEXIT_CRITICAL(&lock);
    if (attack && mode_ == RadioMode::Normal) app.attack(router, now);
  } else if (since(now, startedAt_) < 200) {
    return;  // a scan didn't start: wait a moment before trying again
  }
  start(app, now);
}
