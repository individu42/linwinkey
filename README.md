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
- **Loggers:** **Not1MM** (and other XML-RPC clients compatible with `PyWinKeyerSerial`).
  - *Not1MM note:* Start **LinWinKey before Not1MM** so Not1MM discovers `setspeed` and `clearbuffer` at startup. Speed sync is one-way (`Not1MM` → `LinWinKey`).

## Installation (Debian / Ubuntu / Linux Mint)

Download `linwinkey_1.0.0_amd64.deb` from the [Releases](https://github.com/individu42/linwinkey/releases) page and install:

```bash
sudo apt install ./linwinkey_1.0.0_amd64.deb
```

Launch from your application menu (**LinWinKey**) or run:

```bash
linwinkey
```

## Build from Source

Requires CMake (≥ 3.20), a C++20 compiler, and Qt6 (`qt6-base-dev`).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build -j
```

To build a `.deb` package:

```bash
cpack --config build/CPackConfig.cmake -B build
```

## Credits

Based on the original [PyWinKeyerSerial](https://github.com/mbridak/PyWinKeyerSerial) by Michael Bridak (K6GTE).

## License

GPL-3.0-or-later — Copyright (C) 2026 Stephane Montpetit (VE2SG).  
Based on [PyWinKeyerSerial](https://github.com/mbridak/PyWinKeyerSerial) — Copyright (C) 2021–2026 Michael Bridak (K6GTE). See [LICENSE](LICENSE).

Bundled font `assets/JetBrainsMono-Regular.ttf` is licensed under the SIL Open Font License 1.1 — Copyright 2020 The JetBrains Mono Project Authors. See [assets/OFL.txt](assets/OFL.txt).
