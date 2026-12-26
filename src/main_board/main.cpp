// Snifr main board: screen, buttons, Wi-Fi ears, motion, battery, GPS, and the wire from the Bluetooth board.
// What it all means is decided in lib/snifr_core. This file only connects that to the hardware.
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <driver/rtc_io.h>
#include <esp_heap_caps.h>
#include <esp_partition.h>
#include <esp_sleep.h>
#include "app.h"
#include "battery.h"
#include "board_setup.h"
#include "motion.h"
#include "screen.h"
#include "wifi_ears.h"

using namespace snifr;

static Lcd lcd;
static App app;
static WifiEars ears;
static LinkReader wire;
static Gps gps;
static GpsSpeed gpsSpeed;
static CameraList cameras;
static Motion motionChip;
static uint16_t *picture, *shown;

struct InputEvent { enum : uint8_t { Button, Move } kind; Btn btn; Press press; uint32_t at; float g[3], dps[3]; };
static QueueHandle_t inputs;
static bool motionOk = false;

// Buttons and motion are read here on a steady beat, so slow drawing never misses a tap.
static void readInputs(void*) {
  Button top(600), bottom(1200);
  TickType_t beat = xTaskGetTickCount();
  for (int n = 0;; n++) {
    vTaskDelayUntil(&beat, pdMS_TO_TICKS(5));
    InputEvent e{};
    e.at = millis();
    e.kind = InputEvent::Button;
    if ((e.press = top.update(!digitalRead(PIN_BTN_TOP), e.at)) != Press::None) { e.btn = Btn::Top; xQueueSend(inputs, &e, 0); }
    if ((e.press = bottom.update(!digitalRead(PIN_BTN_BOTTOM), e.at)) != Press::None) { e.btn = Btn::Bottom; xQueueSend(inputs, &e, 0); }
    if (motionOk && n % 4 == 0 && motionChip.get(e.g, e.dps)) { e.kind = InputEvent::Move; xQueueSend(inputs, &e, 0); }
  }
}

static void readBattery(uint32_t now) {
  static uint32_t last = 0;
  static float mv = 0;
  if (mv && since(now, last) < 2000) return;
  last = now;
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(PIN_BATTERY);
  float v = sum / 16.0f * BATTERY_DIVIDER;
  mv = mv ? mv * 0.9f + v * 0.1f : v;
  static int said = -2;
  int p = batteryPercent((int)mv);
  if (said < 0 || p < 0 || abs(p - said) > 1 || p == 0 || p == 100) app.battery(said = p);  // don't flicker between two numbers
}

static void saveMine() {
  if (!app.takeMineChanged()) return;
  Preferences p;
  if (!p.begin("snifr", false)) return;
  if (app.mine().bytes()) p.putBytes("mine", app.mine().data(), app.mine().bytes());
  else p.remove("mine");
  p.end();
}
static void loadMine() {
  Preferences p;
  if (!p.begin("snifr", true)) return;  // nothing saved yet
  uint8_t b[MineList::N * 6];
  size_t n = p.getBytesLength("mine");
  if (n && n <= sizeof b && p.getBytes("mine", b, n) == n) app.mine().load(b, n);
  p.end();
}

static void loadCameras() {
  const esp_partition_t* part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "cameras");
  if (!part) return;
  const void* p = nullptr;
  esp_partition_mmap_handle_t h;
  if (esp_partition_mmap(part, 0, part->size, ESP_PARTITION_MMAP_DATA, &p, &h) != ESP_OK) return;
  if (cameras.load(static_cast<const uint8_t*>(p), part->size)) app.cameras(&cameras);
  else esp_partition_munmap(h);
  Serial.printf("reported cameras loaded: %d\n", cameras.count());
}

static void switchOff() {
  saveMine();
  lcd.fillScreen(0);
  lcd.setBrightness(0);
  lcd.sleep();
  WiFi.mode(WIFI_OFF);
  while (!digitalRead(PIN_BTN_BOTTOM)) delay(10);
  delay(100);
  digitalWrite(PIN_POWER_HOLD, LOW);  // on the battery, this ends here
  delay(500);
  // Still running, so USB is powering it. Sleep until the PWR button is pressed.
  rtc_gpio_pullup_en((gpio_num_t)PIN_BTN_BOTTOM);
  rtc_gpio_pulldown_dis((gpio_num_t)PIN_BTN_BOTTOM);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_BTN_BOTTOM, 0);
  esp_deep_sleep_start();
}

void setup() {
  pinMode(PIN_POWER_HOLD, OUTPUT);
  digitalWrite(PIN_POWER_HOLD, HIGH);  // first, or it switches off when PWR is let go
  pinMode(PIN_BTN_TOP, INPUT_PULLUP);
  rtc_gpio_deinit((gpio_num_t)PIN_BTN_BOTTOM);
  pinMode(PIN_BTN_BOTTOM, INPUT_PULLUP);
  Serial.begin(115200);

  lcd.init();
  lcd.setRotation(LCD_ROTATION);
  lcd.fillScreen(0);
  lcd.setBrightness(180);
  size_t size = SCREEN_W * SCREEN_H * 2;
  picture = static_cast<uint16_t*>(heap_caps_calloc(1, size, MALLOC_CAP_SPIRAM));
  shown = static_cast<uint16_t*>(heap_caps_calloc(1, size, MALLOC_CAP_SPIRAM));
  if (!picture || !shown) {
    lcd.setTextColor(0xFFFFFFu);
    lcd.drawString("snifr: no extra memory (PSRAM) found", 4, 4);
    for (;;) delay(1000);
  }

  static char memory[12];
  snprintf(memory, sizeof memory, "%u MB", (unsigned)((ESP.getPsramSize() + (1 << 19)) >> 20));
  motionOk = motionChip.begin();
  app.motionFound(motionOk);
  readBattery(millis());
  loadMine();
  loadCameras();

  Serial1.setRxBufferSize(4096);
  Serial1.begin(LINK_BAUD, SERIAL_8N1, PIN_LINK_RX, PIN_LINK_TX);
  Serial2.setRxBufferSize(1024);
  Serial2.begin(gpsSpeed.now(), SERIAL_8N1, PIN_GPS_RX, -1);
  ears.begin();

  inputs = xQueueCreate(64, sizeof(InputEvent));
  xTaskCreatePinnedToCore(readInputs, "inputs", 4096, nullptr, 5, nullptr, 1);
  app.begin(millis(), memory);
}

void loop() {
  InputEvent e;
  while (xQueueReceive(inputs, &e, 0) == pdTRUE) {
    if (e.kind == InputEvent::Move) app.motion(e.g, e.dps, e.at);
    else app.press(e.btn, e.press, e.at);
  }
  uint32_t now = millis();

  while (Serial1.available()) {
    LinkMsg m = wire.feed((char)Serial1.read());
    if (m == LinkMsg::None) continue;
    app.linkAlive(now);
    if (m == LinkMsg::Device) app.hear(wire.device(), now, now);
  }
  while (Serial2.available()) gps.feed((char)Serial2.read(), now);
  if (gpsSpeed.step(gps.connected(now), now)) Serial2.updateBaudRate(gpsSpeed.now());
  static uint32_t placedAt = 0;
  if (since(now, placedAt) >= 1000) { placedAt = now; app.place(gps, now); }

  ears.step(app, now);
  readBattery(now);
  app.tick(now);
  saveMine();
  if (app.wantsOff()) switchOff();

  static uint32_t drawnAt = 0;
  static bool first = true, dim = false;
  if (since(now, drawnAt) >= 66) {
    drawnAt = now;
    Canvas c(picture);
    app.render(c, now);
    lcd.show(picture, shown, first);
    first = false;
    if (app.resting() != dim) { dim = app.resting(); lcd.setBrightness(dim ? 70 : 180); }
  }
  delay(2);
}
