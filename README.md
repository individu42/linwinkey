# LinWinKey

A lightweight C++20 / Qt6 CW serial keyer controller and XML-RPC bridge for Linux, compatible with the **K1EL WinKeyer** serial protocol (1200 8N2) and K3NG WinKeyer emulators.

![LinWinKey](assets/screenshot.png)

## Features

- **Serial Keyer Control (1200 8N2, DTR high / RTS low):**
  - Speed control (spinbox + hardware speed pot readback)
  - Configurable **0–10** programmable CW memory macro buttons (`msg 1`–`msg 10`, default `6`)
  - Live keyboard CW sending box and echoed character display
  - Checkable **Tune** button for steady carrier / keydown
  - Settings dialog for WinKeyer mode register, weighting (%), PTT lead/tail (ms), Farnsworth WPM, and sidetone frequency
- **XML-RPC Server (`/RPC2`):**
  - Default `127.0.0.1:8000`, with editable port (`1`–`65535`) and optional LAN access (`0.0.0.0`) in Settings
  - Compatible with loggers such as **Not1MM**
  - Methods: `k1elsendstring`, `setspeed`, `sendblended`, `tuneon`, `tuneoff`, `clearbuffer`, `system.listMethods`
- **UI & Configuration:**
  - Adwaita-inspired Dark & Light themes with a quick toggle (`Light` / `Dark`) on the main window
  - Configuration saved to `~/.config/linwinkey/settings.json` (auto-migrated from `~/.pywinkeyer.json` if present)

## Compatibility

- **Operating System:** Linux (Debian / Ubuntu / Linux Mint). *macOS is not currently supported (serial port discovery scans Linux `/dev/serial/by-id`, `/dev/ttyUSB*`, and `/dev/ttyACM*`).*
- **Hardware / Protocol:** K1EL WinKeyer serial protocol (`1200 8N2`, DTR high / RTS low) and K3NG / Arduino WinKeyer emulators.
  - *Recommended:* **Arduino Nano** running the [K3NG CW Keyer](https://github.com/k3ng/k3ng_cw_keyer) sketch ([download sketch ZIP](https://github.com/k3ng/k3ng_cw_keyer/archive/refs/heads/master.zip)) with WinKeyer emulation enabled.
- **Loggers:** **Not1MM** (and other XML-RPC clients compatible with `PyWinKeyerSerial`).
  - *Not1MM note:* Start **LinWinKey before Not1MM** so Not1MM discovers `setspeed` and `clearbuffer` at startup. Speed sync is one-way (`Not1MM` → `LinWinKey`).

## Installation (Debian / Ubuntu / Linux Mint)

Download [`linwinkey_1.0.0_amd64.deb`](https://github.com/individu42/linwinkey/releases/download/v1.0.0/linwinkey_1.0.0_amd64.deb) (or browse all [Releases](https://github.com/individu42/linwinkey/releases)) and install:

```bash
sudo apt install ./linwinkey_1.0.0_amd64.deb
```

Make sure your user is in the `dialout` group for serial port access (log out and back in after adding):

```bash
sudo usermod -aG dialout "$USER"
```

Launch from your application menu (**LinWinKey**) or run:

```bash
linwinkey
```

## Build from Source

Requires CMake (≥ 3.20), a C++20 compiler, and Qt6 (`qt6-base-dev`).

1. Install build dependencies (Debian / Ubuntu / Linux Mint):

```bash
sudo apt update
sudo apt install -y git cmake g++ qt6-base-dev dpkg-dev
```

2. Clone and build:

```bash
git clone https://github.com/individu42/linwinkey.git
cd linwinkey
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build -j
```

3. Run directly, install system-wide, or build a `.deb` package:

```bash
# Run without installing
./build/linwinkey

# Or install system-wide
sudo cmake --install build

# Or build a .deb package
cpack --config build/CPackConfig.cmake -B build
```

## Credits

Based on the original [PyWinKeyerSerial](https://github.com/mbridak/PyWinKeyerSerial) by Michael Bridak (K6GTE).

## License

GPL-3.0-or-later — Copyright (C) 2026 Stephane Montpetit (VE2SG).  
Based on [PyWinKeyerSerial](https://github.com/mbridak/PyWinKeyerSerial) — Copyright (C) 2021–2026 Michael Bridak (K6GTE). See [LICENSE](LICENSE).

Bundled font `assets/JetBrainsMono-Regular.ttf` is licensed under the SIL Open Font License 1.1 — Copyright 2020 The JetBrains Mono Project Authors. See [assets/OFL.txt](assets/OFL.txt).
