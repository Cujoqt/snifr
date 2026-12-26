# Snifr

Snifr is a small handheld that shows the Wi-Fi and Bluetooth signals around you. It runs on two ESP32 boards, with a 2.8 inch screen and two buttons.

![Snifr on a table, with signals spreading from the things around it](docs/hero.png)

> **This code has not run on a real board yet.** Both programs compile, and the parts that don't need hardware are tested on a computer. Radio range, warning accuracy, battery readings and some pins still need checking on the real thing.

## How it works

![A signal's path from the air, through the two boards and the shared list, to the screen](docs/signals.gif)

The screen board listens for Wi-Fi and the small board listens for Bluetooth. The small board sends what it hears down one wire. Everything ends up in one list, which is checked for warnings and drawn on the screen.

The pictures on this page are 3D drawings, not photos. The screens in them are drawn by Snifr's real code, fed with made-up signals.

## The five views

![The five views: both, Wi-Fi, BT, radar, flock](docs/views.png)

| Button | Tap | Hold |
| --- | --- | --- |
| BOOT (top) | next view | open the chosen signal, or go back |
| PWR (bottom) | next row | switch on or off |

In an opened signal, tapping PWR pauses it. In an opened tracker, it marks the tracker as yours. In the radar, tapping PWR picks the next signal and holding BOOT starts a new turn.

### Radar

![A person turns on the spot while the radar fills in](docs/turn.gif)

The antennas hear how strong a signal is, not where it comes from. So you hold Snifr to your chest and turn around once, in about a minute. Your body weakens whatever is behind you, and that dip gives each signal a rough side. The result is out of date once you walk away. This needs the board's motion chip.

### Flock

![A camera that is heard now, and cameras people have reported](docs/flock.gif)

This view keeps two things apart:

- **Heard**: a Wi-Fi or Bluetooth pattern like the ones Flock cameras are reported to use. It is only ever a *possible* match.
- **Reported**: the nearest cameras people have put on OpenStreetMap, with distance and direction. This needs the GPS and a camera list (see below). Reports can be old or missing.

Seeing nothing here never means there is no camera.

## Warnings

Red is only used for warnings. Any tap clears one.

| Warning | When it shows |
| --- | --- |
| Possible tracker | a tag away from its owner has stayed near you for 10 minutes |
| Possible Wi-Fi attack | many "disconnect" messages for one router within a second |
| Possible Flock camera | a strong match is heard |

These rules come from published projects and documents. None has been proven on Snifr.

## What Snifr does not do

- It has no jamming, no attacks, no fake networks and no copying of other people's traffic.
- It never joins a network or connects to a device. Wi-Fi is receive-only. The Bluetooth board asks nearby devices for their names, the way a phone does.
- It never connects to a camera or interferes with it, and saves nothing about it.
- It never saves or sends your position.
- When it is switched off it remembers one thing: up to 8 trackers you marked as yours.

## Parts and wiring

- Waveshare ESP32-S3-LCD-2.8 (the version without touch)
- Seeed Studio XIAO ESP32C3
- BN-220 GPS (optional, for reported cameras)

| From | To the Waveshare board |
| --- | --- |
| XIAO D6 (TX) | GPIO44 (RX) |
| XIAO D7 (RX) | GPIO43 (TX) |
| GPS TX | GPIO18 |
| GND of both | GND |

Check each part's power needs before you connect it. All pins are in [`include/board_setup.h`](include/board_setup.h), where the unconfirmed ones are marked.

## Load it

Install [PlatformIO](https://platformio.org), then plug in one board at a time:

```
pio run -e main_board -t upload
pio run -e bt_board -t upload
```

If the screen shows the wrong colours or is upside down, change the screen settings in `include/board_setup.h`.

### Add the reported cameras

```
python3 tools/camera_list.py download
pip install esptool
python3 tools/camera_list.py load --port COM5
```

Use your own port in place of `COM5`. Run this by hand now and then, not on a schedule, because the map server is shared. The download has not been tried against the real server yet.

## Where things are

| Folder | What is in it |
| --- | --- |
| `lib/snifr_core` | everything Snifr decides and draws, with no board code in it |
| `src/main_board`, `src/bt_board` | the thin part that talks to the hardware |
| `test_host` | tests that run on a computer |
| `design` | the drawings the screens are compared with |
| `docs/visuals` | the source of the 3D pictures |

Run the tests with `make -j4 test`. You need a C++ compiler, Python, numpy and Pillow. They cover the lists, warnings, radar and buttons, and compare 302 screens with the approved design. GitHub runs them and compiles both programs on every push.

To redraw the 3D pictures, install Node, ffmpeg, `three` and `playwright`, then run `node docs/visuals/render.mjs all`.

## Credits

Camera data (c) OpenStreetMap contributors, [ODbL](https://www.openstreetmap.org/copyright). Many of the cameras were mapped by people using [DeFlock](https://deflock.org). The other credits are in [THIRD_PARTY.md](THIRD_PARTY.md).
