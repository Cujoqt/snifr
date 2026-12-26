// Snifr Bluetooth board: listens for Bluetooth LE and passes what it hears down the wire, one line per device.
// It asks devices for their names the way a phone's Bluetooth list does (an "active scan"). It never connects to one.
#include <Arduino.h>
#include <NimBLEDevice.h>
#include "board_setup.h"
#include "devices.h"
#include "link.h"

using namespace snifr;

static DeviceTable table;
static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

class Ears : public NimBLEScanCallbacks {
  static void take(const NimBLEAdvertisedDevice* d) {
    const auto& p = d->getPayload();
    AdvInfo i = parseAdv(p.data(), p.size());
    Addr a;
    const uint8_t* v = d->getAddress().getBase()->val;  // stored last byte first
    for (int k = 0; k < 6; k++) a.b[k] = v[5 - k];
    int rssi = d->getRSSI();
    uint32_t now = millis();
    portENTER_CRITICAL(&lock);
    table.heard(a, rssi, i, now);
    portEXIT_CRITICAL(&lock);
  }
  void onDiscovered(const NimBLEAdvertisedDevice* d) override { take(d); }
  void onResult(const NimBLEAdvertisedDevice* d) override { take(d); }
};
static Ears ears;
static NimBLEScan* scan;

void setup() {
  Serial.begin(115200);
  Serial1.setTxBufferSize(2048);
  Serial1.begin(LINK_BAUD, SERIAL_8N1, PIN_BT_LINK_RX, PIN_BT_LINK_TX);
  NimBLEDevice::init("");
  scan = NimBLEDevice::getScan();
  scan->setScanCallbacks(&ears, true);  // true: report every advert, the radar needs them
  scan->setActiveScan(true);
  scan->setInterval(100);
  scan->setWindow(100);
  scan->setMaxResults(0);               // don't keep a list here
  scan->start(0, false);
}

void loop() {
  static uint32_t beatAt = 0;
  uint32_t now = millis();
  char line[LINK_LINE];
  Sighting s;
  for (;;) {
    if (Serial1.availableForWrite() < (int)LINK_LINE) break;
    portENTER_CRITICAL(&lock);
    bool any = table.next(s, now);
    portEXIT_CRITICAL(&lock);
    if (!any) break;
    int n = encodeDevice(s, line, sizeof line);
    if (n) Serial1.write((const uint8_t*)line, n);
  }
  if (now - beatAt >= 1000) {
    beatAt = now;
    // The heartbeat means "still listening", so restart the scan if it stopped, and stay silent until it runs.
    if (scan->isScanning() || scan->start(0, false)) {
      int n = encodeHeartbeat(line, sizeof line);
      Serial1.write((const uint8_t*)line, n);
    }
  }
  delay(5);
}
