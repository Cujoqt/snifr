// The QMI8658 motion chip: turning speed and which way is down.
#pragma once
#include <Wire.h>
#include "board_setup.h"

class Motion {
 public:
  bool begin() {
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000);
    Wire.setTimeOut(20);
    for (uint8_t a : {0x6B, 0x6A}) {
      addr_ = a;
      uint8_t id = 0;
      if (!read(0x00, &id, 1) || id != 0x05) continue;
      write(0x60, 0xB0);        // restart the chip
      delay(20);
      return write(0x02, 0x40)  // read several registers in one go
             && write(0x03, 0x16)  // 4 g, 125 readings a second
             && write(0x04, 0x46)  // 256 degrees a second, 125 readings a second
             && write(0x08, 0x03); // both on
    }
    return false;
  }
  bool get(float g[3], float dps[3]) {
    uint8_t d[12];
    if (!read(0x35, d, sizeof d)) return false;
    for (int i = 0; i < 3; i++) {
      g[i] = (int16_t)(d[2 * i] | d[2 * i + 1] << 8) * (4.0f / 32768);
      dps[i] = (int16_t)(d[6 + 2 * i] | d[7 + 2 * i] << 8) * (256.0f / 32768);
    }
    return true;
  }

 private:
  uint8_t addr_ = 0;
  bool write(uint8_t reg, uint8_t v) {
    Wire.beginTransmission(addr_);
    Wire.write(reg);
    Wire.write(v);
    return Wire.endTransmission() == 0;
  }
  bool read(uint8_t reg, uint8_t* out, size_t n) {
    Wire.beginTransmission(addr_);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom((int)addr_, (int)n) != (int)n) return false;
    for (size_t i = 0; i < n; i++) out[i] = (uint8_t)Wire.read();
    return true;
  }
};
