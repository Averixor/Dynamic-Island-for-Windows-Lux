# Dynamic Island for Windows Lux — v1.2.5

- **Date:** 2026-12-22

## Highlights since v1.2.4

- Adopted GPL-3.0-only for the combined project, retained previously granted MIT permissions and restored upstream attribution.
- Added license and source access to the tray menu, embedded the license notices in the executable and included them in the installer and release assets.
- Updated settings cards, navigation, live search and theme color controls.
- Adjusted idle visibility settings and expanded island positioning.
- Added automatic patch numbering for local release builds.

## Origin

The island implementation lives in `app/island.cpp` and is compiled into the application executable.

## What’s included

- Dynamic island overlay (media, volume, clipboard, battery, weather, calendar, system monitor, Bluetooth, DND, focus timer, lyrics)
- Quick Lookup (dictionary / Wikipedia)
- DWM blur / acrylic backdrop (separate non-layered windows via WCA)
- File tray (OLE drop + atomic persist; corrupt JSON → `.bad` + defaults)
- Game overlay metrics (idle without a game is fine)
- Multi-language UI via `General.Language`
- Tray icon, custom settings dialog, HKCU autostart
- Flat JSON settings + separate `runtime.json`, rotating logs
- `--smoke-test` / `--test-json` / `--log-level=` (exit codes: see [app/README.md](app/README.md) → Exit codes — 0 OK, 1 init, 2 workers stuck, 3 smoke frame, 4 test-json)
- Portable and installed builds use static CRT (`/MT`) — **no Visual C++ redistributable required**

## Architecture

The Win32 executable owns its process lifecycle, settings dialog, tray icon, autostart, and storage. The island implementation is compiled from `app/island.cpp`.

## Minimum OS

- Windows 10 **1809+** (SMTC, `SetWindowCompositionAttribute`)
- Windows 11 recommended for acrylic backdrop

## Known limitations

See [app/README.md](app/README.md) → **Known limitations**.  
Dual-monitor soak and live dual-install update from 1.2.0 are **not** covered by this release’s automated test pass.

## Attachments (GitHub Release)

All of the following are produced by `scripts\release.bat` / `scripts\make-release-assets.bat` and attached to the GitHub Release:

- `DynamicIslandLux-<version>.exe` — installer (Inno, per-user, no admin; same AppId / `UsePreviousAppDir=yes` for in-place update)
- `DynamicIslandLux-Portable-<version>.exe` — portable Release x64 (`/MT`), run without installing; no VC++ redist
- `LICENSE` — GNU GPL version 3 only
- `LICENSE-MIT` — MIT conditions and copyright notices for existing MIT material
- `NOTICE` — copyright, upstream attribution and corresponding source information
- `INSTALL.txt`
- `RELEASE_NOTES.md` — this file
- `SHA256SUMS.txt` — `sha256sum -c` compatible (`<64-hex><two spaces><filename>` per line for the two binaries)

```bat
scripts\release.bat
```

Or step-by-step:

```bat
app\build.bat
scripts\make-release-assets.bat
```

In Properties → Details, check that File version and Product version match the version in the heading. The numeric Windows version adds a trailing zero.
