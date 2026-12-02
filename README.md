# AstraPod (iPod Video 5.5G Edition)

AstraPod is a Rockbox-based custom firmware for the **iPod Video 5G / 5.5G (`ipodvideo`)**, specifically tuned and streamlined for the **Late-2006 iPod Video 80 GB (64 MB RAM, PP5022 80 MHz, 320×240 LCD, Toshiba HDD, Wolfson WM8758 DAC)**.

It replaces Rockbox's legacy skin engine with a single, native dark interface (**Scrim**), pairs it with pixel-native **Noto Sans / HarmonyOS Sans** typography (full CJK, Latin, Cyrillic, Arabic, and symbol coverage), upgrades the WM8758 audio pipeline, and trims unused legacy themes, games, and plugins to maximize free RAM, battery life, and HDD longevity.

---

## Features

- **Native Scrim dark interface**: Full-screen album art Now Playing with frosted scrim overlay and spectrum visualizer, clean dark menus with smooth animated transitions, Cover Flow 3D album browser, and instant A–Z Index Mode.
- **Classic-style horizontal sliders**: Dedicated Scrim-themed horizontal **Volume** (`Settings → Volume`) and **Brightness** (`Settings → Display → Brightness`) slider screens with speaker/sun icons and live wheel control.
- **Synced & plain lyrics**: Reads embedded `SYLT` / `USLT` tags and sidecar `.lrc` files directly from Now Playing, with smooth auto-scrolling highlighted lines.
- **WM8758 DAC audio quality upgrades**:
  - **0 dB digital ceiling** (preventing inter-sample clipping and PGA distortion).
  - **100 kΩ VMID reference** for lower quiescent noise floor and reduced power draw.
  - **Native 44.1 / 48 kHz sample-rate switching (`Auto`)** — bit-exact playback without unnecessary resampling.
  - **Auto noise-shaped TPDF dithering** and **128× DAC oversampling**.
- **64 MB RAM & HDD power optimizations**:
  - Freed ~3.9 MB of unused hot-font and Classic-only buffers, leaving generous headroom for the 64 MB audio buffer and cover art cache.
  - 128 KB read-ahead file chunks (`BUFFERING_DEFAULT_FILECHUNK`) and HDD wake guards in the artwork cache so browsing and Cover Flow avoid unnecessary disk spin-ups.
  - Dirty-region LCD updates (`ui_flush_dirty`) and slower idle/LCD-off polling (`HZ` / `HZ*2`) to keep CPU sleep high and extend battery life.
  - Fast boot polling (`HZ/25`) and cached Scrim Now Playing fonts across screen transitions.
- **Read-only iTunes synced playlists**: Browse playlists synced from iTunes/Finder alongside local `.m3u` / `.m3u8` playlists.
- **Dock Line Out popup**: Automatically detects 30-pin dock audio accessories and prompts for fixed Line Out vs. variable Headphone output.
- **Streamlined system & settings**:
  - USB Mass Storage identifies cleanly as **`Brik`** (`Brik USB Device`).
  - Trimmed `Settings → System` menu (removed unused `Manage Settings`, `Debug Logs`, `Show Debug Menu`) and `Language` menu (fixed Noto Sans typography, no broken font switcher).
  - Four focused `Start Screen` choices (`Main Menu`, `Cover Flow`, `Music`, `Previous Screen`) and clean one-tap `Sleep` power-off from Home.
  - Rewritten, up-to-date on-device **Explain** help (long-press `Select` on any setting).

---

## Native themes

This edition ships exclusively with the **Scrim** native theme (`Settings → Theme`):

- **Theme**: Locked to **Scrim** (dark high-contrast UI with frosted album art backdrops and 30-pin/click-wheel-first navigation). Legacy Fruit Company / Classic themes and unused bitmap packs have been removed to save RAM and disk space.
- **Animations** (`Settings → Theme → Animations`):
  - **On** *(default)* — Smooth list push/pop transitions, Now Playing handoff, and 3D Cover Flow animations.
  - **Cover Flow** — Animated 3D Cover Flow only; instant list switches for maximum snappiness.
  - **Off** — Instant transitions everywhere for lowest CPU/power usage.
- **Typography**: Pixel-native **Noto Sans / HarmonyOS Sans** (`PBF1` compiled bitmap fonts, sizes 12–26 px plus 56 px Index Mode letters and `24x24-icons.fnt`). No manual font configuration is needed.

---

## Local audio sample rates

The iPod Video 5G / 5.5G uses the **Wolfson WM8758** audio codec. AstraPod configures the hardware audio path for clean, bit-transparent local playback:

| Setting | Default | Notes |
| --- | --- | --- |
| **Sample Rate** | **Auto** (44.1 / 48 kHz) | Switches the WM8758 PLL natively to match 44.1 kHz (CD/FLAC/ALAC/MP3/AAC) or 48 kHz tracks without software resampling. |
| **DAC Oversampling** | **128×** | Higher oversampling rate on the WM8758 sigma-delta modulator for cleaner ultrasonic roll-off. |
| **Dithering** | **Auto** (noise-shaped TPDF) | Applies noise-shaped TPDF dithering when attenuating or down-converting bit depth. |
| **Volume Ceiling** | **0 dB** | Caps digital/analog gain at 0 dB to prevent clipping. |
| **VMID Impedance** | **100 kΩ** | Lowers analog reference current and noise floor during headphone playback. |

---

## Screenshots

Captured directly from the 64 MB `ipodvideo` simulator running **v1.0.0** (Scrim theme with pixel-native Noto Sans fonts):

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

### Global & Home

| Context | Action | Result |
| --- | --- | --- |
| **Home (Scrim)** | Scroll to bottom (`Sleep`), lift finger, then scroll down again | Reveals semi-hidden **Settings** row |
| **Home** | Select **Sleep** | Powers off the iPod (or pauses & turns off backlight while on charger) |
| **Any menu / list** | Long-press `Menu` | Jump back to Home |
| **Any setting** | Long-press `Select` → **Explain** | Show on-device explanation for that setting |
| **Long lists (Albums, Artists, Tracks)** | Fast wheel scroll | Enter **Index Mode** (giant A–Z letter jump) |
| **Any screen** | Hold `Play/Pause` (~2 s) | Power off / Sleep |
| **Hardware reset** | Hold `Menu` + `Select` (~6 s) | Hard reboot (hold `Menu` during Apple logo to boot Stock Apple OS) |

### Now Playing

| Action | Result |
| --- | --- |
| **Scroll wheel** | Adjust volume |
| **Short-press `Select`** | Cycle overlay / scrub bar / lyrics view |
| **Long-press `Select`** | Open Now Playing context menu (Lyrics, Queue, Sleep Timer, Playback Settings) |
| **`Play/Pause`** | Play / Pause |
| **`Next` / `Previous`** | Next / Previous track (hold to seek) |
| **`Menu`** | Return to previous list / Home |

### Cover Flow

| Action | Result |
| --- | --- |
| **Scroll wheel** | Flip through album covers |
| **`Select`** | Flip cover to view album tracklist (or play) |
| **`Menu`** | Exit Cover Flow back to Home |

---

## Installing on iPod Video 5.5G

Prebuilt binaries for **iPod Video 5G / 5.5G (`ipodvideo`)** are published on the [**GitHub Releases**](https://github.com/theMeisters/AstraPod-for-ipv/releases/latest) page (and mirrored on the [`prebuilt-ipodvideo`](https://github.com/theMeisters/AstraPod-for-ipv/tree/prebuilt-ipodvideo) branch).

### Release artifacts (`v1.0.0`)

| File | Description | SHA-256 |
| --- | --- | --- |
| **`astrapod-ipodvideo.zip`** (~47 MB) | Complete `.rockbox/` directory: `rockbox.ipod`, codecs, 10 pixel-native Noto Sans `.pbf` fonts + `24x24-icons.fnt`, `default-config.cfg`, rewritten `settings-help.txt`, `trim.config`, and language files. | `9c739f3e6eab66fad078c37383e25302f93c5a9fb4dc25d573a91396aa9ff498` |
| **`astrapod-bootloader-5g.zip`** (~156 KB) | Rockbox dual-boot bootloader (`bootloader-ipodvideo.ipod`) for first-time installation via Rockbox Utility (`rbutil`) or `ipodpatcher`. | `02774ca50854d2670c1a873293a66c8d6f3628cb72e7a4aaf9a97ecf0f277a0b` |
| **`SHA256SUMS.txt`** | Checksums for verifying downloads. | — |

### 1. First-time installation (new iPod without Rockbox)

1. Format/restore the iPod in **FAT32 (Windows format)** via iTunes if it is currently Mac-formatted (HFS+).
2. Download **`astrapod-ipodvideo.zip`** and **`astrapod-bootloader-5g.zip`** from the [latest Release](https://github.com/theMeisters/AstraPod-for-ipv/releases/latest).
3. Install the bootloader onto the iPod using **Rockbox Utility** (choose *Install Bootloader* for iPod Video 5G/5.5G, or flash `bootloader-ipodvideo.ipod` from `astrapod-bootloader-5g.zip` with `ipodpatcher`).
4. Extract **`astrapod-ipodvideo.zip`** directly to the **root** of the iPod drive so that `.rockbox/` sits at the top level (`<iPod>/.rockbox/rockbox.ipod`).
5. Safely eject the iPod and reboot (`Menu` + `Select` until the screen clears).

### 2. Upgrading an existing AstraPod / Rockbox installation

1. Connect the iPod to your computer (it mounts as **`Brik`**).
2. Extract **`astrapod-ipodvideo.zip`** directly to the root of the iPod, **overwriting existing files** inside `.rockbox/`.
   - Your existing `.rockbox/config.cfg`, database, and music library are preserved.
   - If you previously used an older theme or font setting, open `Settings → Theme` to verify **Scrim** is active.
3. Safely eject and reboot.

### 3. Hardware & storage tips (original Toshiba HDD vs. SD/SSD mod)

- **Original 80 GB Toshiba HDD**: AstraPod's 128 KB chunked buffering, 64 MB RAM buffer, and artwork cache wake guards are tuned out of the box to minimize spin-ups and maximize battery life. After adding a large batch of music, run `Settings → Database → Update Database` while plugged into power.
- **iFlash / SD / SSD mods**: Fully supported. You can leave **Animations** set to **On** with zero disk spin-up latency.

### 4. Dual-booting & uninstalling

- **Boot Stock Apple OS**: Reboot (`Menu` + `Select`) and immediately flip the **Hold** switch ON (or hold `Menu`) before the Rockbox bootloader loads.
- **Uninstall**: Use Rockbox Utility → *Uninstall Bootloader* and delete the `.rockbox/` folder from the iPod root.

---

## Connecting to a computer

- **USB Identity**: When connected to Windows, macOS, or Linux, the iPod mounts as a standard USB Mass Storage drive named **`Brik`** (`Brik USB Device`).
- **Charge Only mode**: To charge from a computer USB port without mounting the disk, hold **`Select`** while plugging in the cable (or enable **USB Charge Only** in `Settings → System → Battery & Power`).
- **Safe ejection**: Always eject the drive from your OS before unplugging to prevent FAT32 corruption on the iPod's HDD/SD storage.
- **Troubleshooting**:
  - If the iPod does not mount in AstraPod, reboot into **Disk Mode** (`Menu` + `Select`, then immediately hold `Select` + `Play/Pause` when the Apple logo appears) to access the drive and repair or replace `.rockbox/`.

---

## Credits and licence

- Built on [**Rockbox**](https://www.rockbox.org/) and the **AstraPod / PodBox** UI architecture.
- Typography powered by **Noto Sans**, **HarmonyOS Sans / HarmonyOS Sans SC**, **Fusion Pixel**, and **Material Design Icons** (see `.rockbox/fonts/LICENSE-*.txt` and `NOTICE-HarmonyOS-Sans.txt` inside the release archive).
- Licensed under the **GNU General Public License v2 (or later)** — see [`apps-ipod/COPYING`](apps-ipod/COPYING) and [`LICENCE`](LICENCE).
