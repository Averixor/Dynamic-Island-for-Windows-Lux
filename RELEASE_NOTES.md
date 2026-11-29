# Dynamic Island for Windows Lux — v1.2.2

Windows application release.

- **Tag:** `v1.2.2`
- **Date:** 2026-11-29

The git tag is the source of truth for the release commit. Do not paste a commit hash here — editing the notes after the tag moves HEAD off the tag.

## Highlights since v1.2.1

- **Settings shell redesign** — Fluent layout: 840×620 window, full-height sidebar (200 DIP), search and page title above content, footer bar with aligned actions
- **Global search** — matches across all categories with relevance sort, no duplicates, category label on each hit, optional match highlight
- **Search jump** — activating a result selects its category, scrolls the row into view without moving the dialog window, and keeps the search query until cleared
- **Navigation polish** — General-first sidebar order; rounded selected/hover nav with accent bar
- **Themed search field** — no classic client-edge chrome; Esc clears the query, Enter jumps to the top match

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
- `--smoke-test` / `--test-json` / `--log-level=` / exit codes 0–4

## Architecture

The Win32 executable owns its process lifecycle, settings dialog, tray icon, autostart, and storage. The island implementation is compiled from `app/island.cpp`.

## Minimum OS

- Windows 10 **1809+** (SMTC, `SetWindowCompositionAttribute`)
- Windows 11 recommended for acrylic backdrop

## Known limitations

See `app/README.md` → **Known limitations**. Dual-monitor soak and live dual-install update from 1.2.0 are not part of this release pass.

## Attachments (GitHub Release)

- `DynamicIslandLux-1.2.2.exe` — installer (Inno, per-user, no admin; same AppId / `UsePreviousAppDir=yes` for in-place update)
- `DynamicIslandLux-Portable-1.2.2.exe` — portable Release x64 (`/MT`), run without installing
- `LICENSE`
- `NOTICE`
- `INSTALL.txt`
- `RELEASE_NOTES.md`
- `SHA256SUMS.txt` (`sha256sum -c` compatible)

```bat
scripts\release.bat
```

Or step-by-step:

```bat
app\build.bat
scripts\make-release-assets.bat
```

Verify Properties → Details on the exe shows **File version 1.2.2**, CompanyName Dynamic Island Lux, ProductName Dynamic Island for Windows Lux.
