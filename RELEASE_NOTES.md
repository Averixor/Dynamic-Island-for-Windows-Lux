# Dynamic Island for Windows Lux — v1.2.4

Windows application release.

- **Tag:** `v1.2.4`
- **Date:** 2026-11-30

The git tag is the source of truth for the release commit. Avoid committing changes to these notes after tagging — the tag will point to an older commit than the notes file.

## Highlights since v1.2.3

- **Settings hover tooltips** — every sidebar group and setting row shows a short en/uk/ru tip explaining what it does
- **Behavior clarity** — Auto-hide label shortened; “Show after auto-hide” renamed and disabled when auto-hide is off (not the same as Expand mode)
- **Island text stability** — freeze marquee / side-notice layout height so toast geometry no longer jitters while visible
- **Settings help table** — generated sorted help entries with binary-search lookup (clangd-friendly, no STL in the loc header)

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

- `DynamicIslandLux-1.2.4.exe` — installer (Inno, per-user, no admin; same AppId / `UsePreviousAppDir=yes` for in-place update)
- `DynamicIslandLux-Portable-1.2.4.exe` — portable Release x64 (`/MT`), run without installing; no VC++ redist
- `LICENSE` — MIT
- `NOTICE` — short copyright notice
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

Verify Properties → Details on the exe: **File version** / **Product version** string `1.2.4` (binary VERSIONINFO is `1.2.4.0`), **CompanyName** `Dynamic Island Lux`, **ProductName** `Dynamic Island for Windows Lux` (from `app/version.rc.in`).
