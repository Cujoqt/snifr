# Other people's work in Snifr

| What | Where it is used | Licence |
| --- | --- | --- |
| [flock-you](https://github.com/colonelpanichacks/flock-you) | the address list and Wi-Fi search pattern in `lib/snifr_core/src/frames.cpp` | MIT |
| [LovyanGFX](https://github.com/lovyan03/LovyanGFX) | drives the screen; its AsciiFont8x16 letters are copied into `lib/snifr_core/src/tables.h` and `design/` | see its licence file |
| [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) | Bluetooth on the small board | see its licence file |
| [Arduino for ESP32](https://github.com/espressif/arduino-esp32) | runs both boards | see its licence file |
| [OpenStreetMap](https://www.openstreetmap.org/copyright) | the reported camera list, which you download yourself | (c) OpenStreetMap contributors, ODbL |
| [three.js](https://threejs.org) | draws the README's 3D pictures; not part of Snifr | MIT |

Ideas and facts, with no code copied:

- [FindMy.py](https://github.com/malmeloo/FindMy.py) describes how Apple's Find My tags announce themselves.
- [ESP32-DIV](https://github.com/cifertech/ESP32-DIV) was the example project. Its attack features are left out on purpose.
- [DeFlock](https://deflock.org) is where many of the cameras on OpenStreetMap were reported.

**To do before making this repository public:** copy the full licence texts of flock-you and LovyanGFX into this file. If you share `cameras.bin`, it stays under the ODbL.
