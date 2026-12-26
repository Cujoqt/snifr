// The ST7789 screen, driven by LovyanGFX. Only rows that changed are sent.
#pragma once
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "board_setup.h"
#include "canvas.h"

class Lcd : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789 panel_;
  lgfx::Bus_SPI bus_;
  lgfx::Light_PWM light_;

 public:
  Lcd() {
    auto b = bus_.config();
    b.spi_host = SPI2_HOST;
    b.spi_mode = 0;
    b.freq_write = LCD_SPEED_HZ;
    b.spi_3wire = true;
    b.use_lock = true;
    b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = PIN_LCD_SCLK;
    b.pin_mosi = PIN_LCD_MOSI;
    b.pin_miso = -1;
    b.pin_dc = PIN_LCD_DC;
    bus_.config(b);
    panel_.setBus(&bus_);
    auto p = panel_.config();
    p.pin_cs = PIN_LCD_CS;
    p.pin_rst = PIN_LCD_RST;
    p.pin_busy = -1;
    p.panel_width = p.memory_width = snifr::SCREEN_W;
    p.panel_height = p.memory_height = snifr::SCREEN_H;
    p.readable = false;
    p.invert = LCD_INVERT;
    p.rgb_order = LCD_RGB_ORDER;
    p.bus_shared = false;
    panel_.config(p);
    auto l = light_.config();
    l.pin_bl = PIN_LCD_LIGHT;
    l.freq = 20000;
    l.pwm_channel = 7;
    light_.config(l);
    panel_.setLight(&light_);
    setPanel(&panel_);
  }

  // now and shown are full pictures; shown is what the screen holds already.
  void show(const uint16_t* now, uint16_t* shown, bool all) {
    using namespace snifr;
    const int BAND = 16;  // one row of text
    startWrite();
    for (int y = 0; y < SCREEN_H; y += BAND) {
      const uint16_t* a = now + y * SCREEN_W;
      uint16_t* b = shown + y * SCREEN_W;
      if (!all && !memcmp(a, b, BAND * SCREEN_W * 2)) continue;
      memcpy(b, a, BAND * SCREEN_W * 2);
      pushImage(0, y, SCREEN_W, BAND, reinterpret_cast<const lgfx::rgb565_t*>(a));
    }
    endWrite();
  }
};
