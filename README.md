# Dynamic Island for Windows Lux

[![Latest release](https://img.shields.io/github/v/release/Averixor/Dynamic-Island-for-Windows-Lux)](https://github.com/Averixor/Dynamic-Island-for-Windows-Lux/releases/latest)
[![License: GPL-3.0](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

Living pill overlay for Windows 10 / 11, inspired by the iPhone Dynamic Island. A Win32 application with its own settings, tray icon, and autostart.

**Published release:** [Latest release](https://github.com/Averixor/Dynamic-Island-for-Windows-Lux/releases/latest). Local builds may have a newer version.

**License:** [GPL-3.0-only](LICENSE)  
**Privacy:** [PRIVACY.md](PRIVACY.md) · **Security:** [SECURITY.md](SECURITY.md)  
**Issues:** [github.com/Averixor/Dynamic-Island-for-Windows-Lux/issues](https://github.com/Averixor/Dynamic-Island-for-Windows-Lux/issues)

### Names

| Role | Value |
| --- | --- |
| Product / UI title | Dynamic Island for Windows Lux |
| Short / tray name | Dynamic Island Lux |
| Install folder & data root | `%LOCALAPPDATA%\DynamicIslandLux\`, `%AppData%\DynamicIslandLux\` |
| HKCU Run / StartupApproved value | `DynamicIslandLux` |
| Installed / built exe | `Dynamic Island Lux.exe` |
| Installer download | `DynamicIslandLux-<version>.exe` |
| Portable download | `DynamicIslandLux-Portable-<version>.exe` |

---

## Install

### Recommended (installer)

1. Download `DynamicIslandLux-<version>.exe` from the [latest release](https://github.com/Averixor/Dynamic-Island-for-Windows-Lux/releases/latest).
2. Run the wizard (per-user install to `%LOCALAPPDATA%\DynamicIslandLux\`, no admin).
3. Optional: enable **Start with Windows** in the wizard or later in Settings.
4. Tray icon appears — right-click for **Settings…** / **Show island**.

To update an existing install, run a newer installer exe — the wizard detects the previous version, keeps settings, closes the running app, removes the old program files and shortcuts, and installs the new version in the same folder (`/SILENT` works too).

### Portable

1. Download `DynamicIslandLux-Portable-<version>.exe` and the `LICENSE`, `LICENSE-MIT` and `NOTICE` files from the release.
2. Put it somewhere permanent that is **not** the installer folder (`%LOCALAPPDATA%\DynamicIslandLux\`). Setup owns that directory. Example: `%USERPROFILE%\Apps\DynamicIslandLux\`.
3. Run it. Optional: enable autostart in Settings.

More detail: [INSTALL.txt](INSTALL.txt). Downloads from GitHub are **not** Authenticode-signed yet (see [Code signing](#code-signing)).

---

## What it does

Collapsed pill: clock, date, media glance. Expand on hover, click, or both (setting **Open on**, default both). After auto-hide, a leftover marker stays at the island’s place: a thin strip (**Standard**) or a date-driven seasonal marker (**Seasonal**, default) — New Year is a fir branch with snow and a hanging bauble that sways. Click the strip, branch, or charm to bring the island back.

| Area | Features |
| --- | --- |
| **Media** | SMTC player, artwork, transport, queue mode, inline volume, scrubber, lyrics, Like/Dislike |
| **System** | Volume, battery, clipboard, Caps/Num Lock, privacy dots (mic/cam) |
| **Info** | Weather (wttr.in), calendar, system monitor (CPU / RAM / GPU / net / disk) |
| **Extras** | File tray, Bluetooth, Do Not Disturb, focus timer, Quick Lookup (dictionary / Wikipedia) |
| **Look** | Pill / Win11 flyout / notch shapes, theme presets, adaptive theme, DWM blur / acrylic |
| **Auto-hide** | Idle timer; leftover **Standard** strip or **Seasonal** marker (`Behavior.AutoHideStyle`) |

**Languages:** Ukrainian (default), English, Russian, and more via `General.Language` (settings UI strings are fully localized for En/Uk/Ru; other language codes fall back to English UI).

---

## Controls

- **Hover and/or click** expands the island (setting **Open on**).
- **Drag** empty pill area to move; offset is saved (when drag-move is enabled).
- **Right-click** → Hide / Reset position / Exit / Settings.
- **Tray** → Show / Settings / Exit.
- **Fullscreen** apps can auto-hide the island (setting).
- After idle auto-hide, click the leftover strip or seasonal charm (or hover it, if **Show after auto-hide** is on).

Like and Dislike sit on the title row of the expanded player. The same toggle covers three ways to reach the real button, and only the app that owns the current system media session is used:

- **Browser** — the companion extension in [`extensions/youtube-bridge`](extensions/youtube-bridge) talks to `127.0.0.1` (setting `Modules.MediaLikeBridgePort`, default **18473**).
- **YouTube Music Desktop** — [Pear Desktop](https://github.com/pear-devs/pear-desktop) (`th-ch/youtube-music`) API server on `127.0.0.1:26538`, and [ytmdesktop](https://github.com/ytmdesktop/ytmdesktop) Companion Server on `127.0.0.1:9863`. For **YTMDesktop v2**, turn on **Settings → Integrations → Companion Server** and approve Lux once (token under `%AppData%\DynamicIslandLux\ytmdesktop_v2_token.txt`). UI Automation cannot reach Like/Dislike inside that Electron app when Companion is off.
- **Other desktop players** — Windows UI Automation finds Like / Dislike (or Spotify’s Save to Your Library) in YouTube Music, Spotify, TIDAL, Deezer, Apple Music, and Chrome/Edge YouTube Music windows. No plugin is required. A player that only exposes Like does not get a fake Dislike.

---

## Data & logs

Created on first launch:

| Path | Purpose |
| --- | --- |
| `%AppData%\DynamicIslandLux\settings.json` | User settings |
| `%AppData%\DynamicIslandLux\runtime.json` | Runtime state |
| `%AppData%\DynamicIslandLux\storage\` | App-owned data storage |
| `%AppData%\DynamicIslandLux\ytmdesktop_v2_token.txt` | YTMDesktop Companion token (after approval) |
| `%LocalAppData%\DynamicIslandLux\logs\lux.log` | Rotating log |

Weather, lyrics, and Quick Lookup send the city or the query you type to third-party services (wttr.in, lrclib.net, dictionaryapi.dev, Wikipedia, Wiktionary). A blank weather city uses IP geolocation only when “Allow IP-based weather when city is blank” is enabled. Full list of hosts and fields: [PRIVACY.md](PRIVACY.md). Uninstall removes the app and autostart; settings/logs stay unless you opt in to delete user data. Track and city lines are written to the log only at Debug level.

---

## Known limitations

- **YTMDesktop v2 Like/Dislike** requires Companion Server + one-time approval; UIA alone is not enough when Companion is off.
- **Like/Dislike** only targets the app that owns the current SMTC session; some players expose Like but not Dislike.
- **Dual-monitor soak** and some multi-display edge cases are still best verified manually (see [app/README.md](app/README.md)).
- **Autostart** can be blocked by Group Policy or Task Manager “Disable”; StalePath rewrites only when *this* exe starts.
- **SmartScreen** (“Windows protected your PC”) on GitHub downloads is expected while the release exe is unsigned. More info → Run anyway. See [Code signing](#code-signing).

---

## Code signing

Current **GitHub Release** installers and portable builds are **unsigned**. Windows SmartScreen may block them. That is not a virus; Authenticode is missing.

This project **intends** to use [SignPath Foundation](https://signpath.org/) free open-source signing once the application is approved. Until then:

- Do **not** assume a download is signed by SignPath.
- Publisher in file Properties stays empty / unknown.
- Local packaging can still use a CA `.pfx` if you have one (`CONTRIBUTING.md`).

After approval, `.github/workflows/release.yml` submits the app exe and then the Inno installer to SignPath from a GitHub-hosted runner. Signed files will show **SignPath Foundation** as the Authenticode publisher (not Averixor). Artifact XML lives in [`.signpath/`](.signpath/).

---

## Requirements

- Windows 10 **1809+** (build 17763+) — SMTC + DWM backdrop APIs  
- Windows 11 recommended for acrylic backdrop  

---

## Build from source

Needs **Visual Studio 2022** (Desktop C++) and **CMake ≥ 3.20**.  
**Visual Studio 2026** (generator `Visual Studio 18 2026`) is also supported and requires **CMake ≥ 4.2**.

```bat
app\build.bat
```

Output: `build\Release\Dynamic Island Lux.exe`

Version for packaging/installer is parsed from `app\CMakeLists.txt` via `scripts\_version.cmd` (keep that `project(… VERSION …)` in sync with tags).

Create the next local release with `scripts\build-release.bat`. It increments the patch number, runs the tests and packages both executables. The previous output stays in `dist`.

To validate and package the committed version for tagging, run the following command. It keeps the existing version.

```bat
scripts\release.bat
```

Installer (needs [Inno Setup](https://jrsoftware.org/isinfo.php) 6+):

```bat
winget install --id JRSoftware.InnoSetup.7 -e
scripts\make-installer.bat
```

Developer notes, smoke flags, exit codes, and release checklist: **[app/README.md](app/README.md)**.  
Settings schema rules: **[CONTRIBUTING.md](CONTRIBUTING.md)**.  
Changelog: **[RELEASE_NOTES.md](RELEASE_NOTES.md)**.

---

## Architecture note

The island implementation is in `app/island.cpp` and is compiled into `Dynamic Island Lux.exe`. The application owns its process lifecycle, settings, tray icon, and autostart.

---

## Uninstall

- **Installed:** Settings → Apps → Dynamic Island for Windows Lux, or Start Menu uninstall.  
  Always removes the app, shortcuts, and HKCU Run / StartupApproved.  
  Settings/runtime/logs under `%AppData%\DynamicIslandLux\` and `%LocalAppData%\DynamicIslandLux\`  
  are kept unless you check **Also delete my settings and user data** (off by default).  
  Silent wipe (Inno Setup): `unins000.exe /SILENT /DELETEUSERDATA=1` — same opt-in as the uninstall checkbox (`{param:DELETEUSERDATA|}` in `installer/DynamicIslandLux.iss`).
- **Portable:** Exit from the tray, delete the exe folder, remove the Run value `DynamicIslandLux` if autostart was enabled, and delete the two folders above if you want them gone.

---

## License

Copyright (c) 2026 Averixor and contributors. The standalone Lux application
and companion extension are distributed under [GNU GPL version 3 only](LICENSE).
You may use, study, modify and redistribute the project under its terms.
Distribution of the GPL-covered software or modified versions requires
corresponding source code and preservation of applicable license notices.

The project is based on [Dynamic Island for Windows](https://github.com/devcode90/Dynamic-Island-for-Windows)
by Himanshu (devcode90) and contributors. Their MIT permissions and the permissions
of earlier MIT-licensed releases continue to apply. See [LICENSE-MIT](LICENSE-MIT)
and [NOTICE](NOTICE).

The source archive attached to the matching [release](https://github.com/Averixor/Dynamic-Island-for-Windows-Lux/releases)
contains the corresponding source and build scripts for official binaries.
The software is provided without warranty as described in the license.
