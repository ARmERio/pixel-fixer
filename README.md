# Pixel Fixer (Nintendo Switch Homebrew)

A simple homebrew application for Nintendo Switch (including Switch Lite) designed to help fix stuck/dead pixels on the console's screen.

It works by rapidly cycling full-screen colors and random noise blocks, similar to [JScreenFix](https://www.jscreenfix.com/), to "unstick" subpixels.

## Features

- **Color Noise** — random colored blocks flickering across the screen (JScreenFix-style)
- **Full Screen** — full-screen rapid color cycling
- **Custom Area** — move and resize the active repair area using the touch screen or D-Pad (L/R to resize)
- Blue-themed UI, 3-button menu, touch and controller navigation
- Works on Switch Lite and regular Switch (homebrew-enabled consoles)

## Requirements

- A homebrew-enabled Nintendo Switch (Atmosphère / custom firmware)
- The console must be able to run `.nro` files via the Homebrew Menu (hbmenu)

## Installation

1. Download `pixel-fixer.nro` from the [Releases](../../releases) page.
2. Copy it to the `switch/` folder on your SD card.
3. Launch the Homebrew Menu (open Album, or hold R while launching any game).
4. Run **PixelFixer**.

## Usage

- **D-Pad / Touch** — select a mode
- **A** — start the selected mode
- **B / PLUS** — return to the menu or exit
- In **Custom Area** mode:
  - **Touch** — move the repair area
  - **D-Pad** — move the area
  - **L / R** — resize the area
  - **B** — stop and return to menu

Run the repair mode for 10–30 minutes. Results vary depending on the type of stuck pixel.

## Building from source

Requires [devkitPro](https://devkitpro.org/) with the `switch-dev` package (libnx).

```bash
make clean
make