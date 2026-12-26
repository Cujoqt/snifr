// Every pin and part choice for both boards. If a part changes, this is the only file to edit.
#pragma once

// ---- Main board: Waveshare ESP32-S3-LCD-2.8 ----
// Screen (ST7789)
#define PIN_LCD_MOSI 45
#define PIN_LCD_SCLK 40
#define PIN_LCD_CS 42
#define PIN_LCD_DC 41
#define PIN_LCD_RST 39
#define PIN_LCD_LIGHT 5
#define LCD_INVERT true       // if black shows as white, change this
#define LCD_RGB_ORDER false   // if orange shows as blue, change this
#define LCD_ROTATION 0        // 2 = upside down
#define LCD_SPEED_HZ 40000000

// Buttons
#define PIN_BTN_TOP 0         // BOOT
#define PIN_BTN_BOTTOM 6      // PWR. UNCONFIRMED: taken from the touch version of this board

// Power. UNCONFIRMED: taken from the touch version of this board
#define PIN_POWER_HOLD 7      // kept high to stay on when running from the battery
#define PIN_BATTERY 8         // reads the battery through a divider
#define BATTERY_DIVIDER 3.0f

// Motion chip (QMI8658). The pins are Waveshare's; whether this version has the chip is UNCONFIRMED
#define PIN_I2C_SCL 10
#define PIN_I2C_SDA 11

// Wire from the Bluetooth board
#define PIN_LINK_RX 44        // from the XIAO's D6 (GPIO21)
#define PIN_LINK_TX 43        // to the XIAO's D7 (GPIO20), not used yet

// GPS (BN-220), optional. Its speed is found by trying the common ones
#define PIN_GPS_RX 18         // from the GPS's TX. UNCONFIRMED: a spare pin; the touch version uses it for its SD card

// ---- Bluetooth board: Seeed XIAO ESP32C3 ----
#define PIN_BT_LINK_TX 21
#define PIN_BT_LINK_RX 20
