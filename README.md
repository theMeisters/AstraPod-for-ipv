# Brik (iPod Video 5.5G Edition)

Brik is a custom Rockbox-based firmware for the **iPod Video 5G / 5.5G (`ipodvideo`)**, tuned for the **Late-2006 80 GB model (64 MB RAM, PP5022 80 MHz, 320×240 LCD, Toshiba HDD, Wolfson WM8758 DAC)**.

It replaces Rockbox's legacy skin engine with a single dark UI (**Scrim**), pixel-native **Noto Sans** fonts, upgraded WM8758 audio, and 64 MB RAM / HDD power optimizations.

---

## Features

- **Scrim dark UI**: Frosted full-screen album art Now Playing, 3D Cover Flow, smooth transitions, and fast A–Z Index Mode.
- **Classic-style sliders**: Horizontal **Volume** (`Settings → Volume`) and **Brightness** (`Settings → Display → Brightness`) sliders.
- **Synced & plain lyrics**: Reads embedded `SYLT`/`USLT` tags and `.lrc` files directly in Now Playing.
- **WM8758 audio upgrades**: 0 dB digital ceiling, 100 kΩ VMID reference, native 44.1 / 48 kHz switching, noise-shaped TPDF dithering, and 128× DAC oversampling.
- **64 MB RAM & HDD power tuning**: Freed ~3.9 MB unused buffers, 128 KB read-ahead chunks, artwork cache HDD wake guards, dirty-region LCD updates, and slower idle/LCD-off polling.
- **Streamlined system**:
  - Mounts over USB as **`Brik`** (`Brik USB Device`).
  - Read-only iTunes synced playlist browsing + automatic 30-pin Dock Line Out prompt.
  - Simplified `System` & `Language` menus, 4 `Start Screen` options (`Main Menu`, `Cover Flow`, `Music`, `Previous Screen`), one-tap `Sleep`, and rewritten on-device **Explain** help (long-press `Select`).

---

## Native themes

- **Theme**: Locked to **Scrim** (legacy themes and bitmap packs removed to save RAM and disk space).
- **Animations** (`Settings → Theme → Animations`): **On** *(default)*, **Cover Flow** *(3D Cover Flow only)*, or **Off** *(instant transitions, lowest power)*.
- **Fonts**: Pixel-native **Noto Sans / HarmonyOS Sans** (`12`–`26 px` + `56 px` Index Mode + `24x24-icons.fnt`). No setup required.

---

## Local audio sample rates

| Setting | Default | Purpose |
| --- | --- | --- |
| **Sample Rate** | **Auto** (44.1 / 48 kHz) | Switches the WM8758 PLL natively without software resampling. |
| **DAC Oversampling** | **128×** | Cleaner ultrasonic roll-off on the WM8758 DAC. |
| **Dithering** | **Auto** | Noise-shaped TPDF dithering when attenuating or down-converting. |
| **Volume Ceiling** | **0 dB** | Prevents digital/PGA clipping. |
| **VMID Impedance** | **100 kΩ** | Lower analog noise floor and quiescent power draw. |

---

## Screenshots

Captured from the 64 MB `ipodvideo` simulator (**v1.0.0**):

### Screens

| Home (`Brik`) | Album Tracklist | Now Playing |
| :---: | :---: | :---: |
| ![Scrim Home](docs/media/scrim-home.png) | ![Album Tracklist](docs/media/scrim-album-tracks.png) | ![Scrim Now Playing](docs/media/scrim-now-playing.png) |

| Settings | Volume Slider | System Menu |
| :---: | :---: | :---: |
| ![Settings](docs/media/scrim-settings.png) | ![Volume Slider](docs/media/scrim-volume-slider.png) | ![System Menu](docs/media/scrim-system.png) |

### Animations & Interactions

| Cover Flow | Now Playing | Synced Lyrics |
| :---: | :---: | :---: |
| ![Cover Flow](docs/media/coverflow-flip.gif) | ![Now Playing](docs/media/now-playing.gif) | ![Synced Lyrics](docs/media/lyrics.gif) |

| List Push Transition | Index Mode (A–Z) |
| :---: | :---: |
| ![List Push](docs/media/list-push.gif) | ![Index Mode](docs/media/index-mode.gif) |

---

## Shortcuts and button combinations

| Context | Action | Result |
| --- | --- | --- |
| **Home (Scrim)** | Scroll to `Sleep`, lift finger, scroll down again | Reveal semi-hidden **Settings** |
| **Home** | Select **Sleep** | Power off (or pause + screen off while charging) |
| **Any list** | Long-press `Menu` | Back to Home |
| **Any setting** | Long-press `Select` → **Explain** | Show setting description |
| **Long lists** | Fast wheel scroll | Enter **Index Mode** (A–Z jump) |
| **Now Playing** | Wheel / `Select` / Long-press `Select` | Volume / Cycle overlay / Context menu (Lyrics, Queue, Sleep Timer) |
| **Cover Flow** | Wheel / `Select` / `Menu` | Flip covers / Open tracklist / Exit |
| **Hardware reset** | Hold `Menu` + `Select` (~6 s) | Reboot (hold `Menu` or flip **Hold** ON to boot Apple OS) |

---

## Installing on iPod Video 5.5G

Prebuilt packages are on [**GitHub Releases**](https://github.com/theMeisters/AstraPod-for-ipv/releases/latest) and the [`prebuilt-ipodvideo`](https://github.com/theMeisters/AstraPod-for-ipv/tree/prebuilt-ipodvideo) branch.

| File | What it is | SHA-256 |
| --- | --- | --- |
| **`astrapod-ipodvideo.zip`** (~47 MB) | The **firmware + UI + fonts** (`.rockbox/` folder). | `9c739f3e6eab66fad078c37383e25302f93c5a9fb4dc25d573a91396aa9ff498` |
| **`astrapod-bootloader-5g.zip`** (~156 KB) | The **Rockbox bootloader** (only needed for first-time setup). | `02774ca50854d2670c1a873293a66c8d6f3628cb72e7a4aaf9a97ecf0f277a0b` |

### 1. First-time installation (stock iPod without Rockbox)

AstraPod runs on top of **Rockbox**, which needs two parts on your iPod:
- **Part A — Bootloader** *(installed once)*: A tiny startup program written to the iPod's hidden system area so it knows to load `.rockbox/` instead of Apple's stock OS when powered on.
- **Part B — Firmware folder (`.rockbox/`)**: The actual AstraPod system, fonts, and audio codecs copied onto the iPod drive like normal files.

**Steps:**
1. **Check disk format**: Your iPod must be **FAT32 (Windows format)**. If it was formatted on a Mac (HFS+), restore it with iTunes on Windows first.
2. **Install the Bootloader (Part A)**:
   - Easiest way: Download [**Rockbox Utility (`rbutil`)**](https://www.rockbox.org/wiki/RockboxUtility), select **iPod Video (5G/5.5G)**, and click **Install Bootloader** *(uncheck everything else—you only need the bootloader)*.
   - Or flash `bootloader-ipodvideo.ipod` from `astrapod-bootloader-5g.zip` manually using `ipodpatcher`.
3. **Copy AstraPod (Part B)**:
   - Download **`astrapod-ipodvideo.zip`** from the [latest Release](https://github.com/theMeisters/AstraPod-for-ipv/releases/latest).
   - Extract it directly to the **root** of your iPod drive so you get `<iPod>/.rockbox/rockbox.ipod` (not `.rockbox/.rockbox/`).
4. **Reboot**: Safely eject the iPod, then hold `Menu` + `Select` (~6 s) until it restarts into AstraPod.
5. **Scan music**: Open `Settings → Database → Update Database` (plug into power if you have a large library on the original HDD).

### 2. Upgrading an existing AstraPod / Rockbox iPod

1. Connect the iPod to your computer (it shows up as **`Brik`**).
2. Extract **`astrapod-ipodvideo.zip`** to the iPod root and **overwrite** files inside `.rockbox/` (your `config.cfg`, database, and music stay untouched).
3. Safely eject and reboot.

### 3. Dual-boot & uninstall

- **Boot Apple Stock OS**: Reboot (`Menu` + `Select`) and immediately flip the **Hold** switch ON (or hold `Menu`) before Rockbox starts.
- **Uninstall**: Run Rockbox Utility → *Uninstall Bootloader*, then delete the `.rockbox/` folder.

---

## Connecting to a computer

- **USB Drive**: Mounts as **`Brik`** (`Brik USB Device`). Always safely eject before unplugging to avoid FAT32 corruption.
- **Charge Only**: Hold **`Select`** while plugging in USB (or set `Settings → System → Battery & Power → USB Charge Only`).
- **Recovery (Disk Mode)**: If the iPod won't mount, hold `Menu` + `Select` to reboot, then immediately hold `Select` + `Play/Pause` at the Apple logo to force Apple Disk Mode and replace `.rockbox/`.

---

## Credits and licence

- Built on [**Rockbox**](https://www.rockbox.org/) and **AstraPod / PodBox**.
- Fonts: **Noto Sans**, **HarmonyOS Sans**, **Fusion Pixel**, **Material Design Icons** (see `.rockbox/fonts/LICENSE-*.txt`).
- Licensed under **GPLv2+** — see [`apps-ipod/COPYING`](apps-ipod/COPYING) and [`LICENCE`](LICENCE).
