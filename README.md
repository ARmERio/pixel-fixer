# Pixel Fixer (Nintendo Switch Homebrew)

A homebrew app for Nintendo Switch (Switch Lite and regular) to fix stuck/dead pixels using rapid color flashing and noise patterns.

## Features
- **Color Noise** — random colored blocks flickering across the screen
- **Full Screen** — full-screen color cycling with 5 patterns (Rainbow, RGB, H-Stripes, V-Stripes, Small Noise)
- **Custom Area** — move and resize the repair area (touch, D-Pad, pinch-to-zoom, L/R)
- **Speed control** — ZL/ZR (10–120 Hz)
- **Pause** — Y
- **Timer** — 5–60 min slider (touch or L/R)
- **Warning screen** — photosensitivity warning on first launch
- **HUD** — remaining time in the corner
- Touch and controller navigation

## Requirements
- Homebrew-enabled Switch (Atmosphère / CFW)
- hbmenu

## Installation
1. Download `pixel-fixer.nro` from [Releases](../../releases)
2. Copy to `/switch/` on SD card
3. Launch Homebrew Menu → **PixelFixer**

## Controls
- **D-Pad / Touch**: select mode in menu
- **A**: start mode
- **Slider**: set timer (5–60 min)
- **B / PLUS**: stop / exit
- **X**: cycle patterns (in Full Screen / Custom Area)
- **ZL / ZR**: adjust speed
- **Y**: pause/resume (in Custom Area also resets area to center)
- **L / R**: resize area in Custom Area
- **Touch (1 finger)**: move area
- **Touch (2 fingers)**: pinch-to-zoom area

## Building
Requires devkitPro with `switch-dev` (libnx):
```bash
make clean
make