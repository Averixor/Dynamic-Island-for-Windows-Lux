# Dynamic Island for Windows Lux — v1.2.10

- **Date:** 2026-12-27

## Karaoke auto-hide

- Media-tab lyrics live in the expanded player and no longer keep the collapsed island visible for the whole track.
- Auto-hide stays off only while collapsed karaoke lyrics are actually showing on the pill.

## Seasonal leftover marker

- After auto-hide, the island can leave a **seasonal marker** instead of a thin strip (`Behavior.AutoHideStyle`, default **Seasonal** / Святкова / Праздничная). **Standard** keeps the previous thin strip.
- The marker follows the calendar: New Year (15 Dec–8 Jan) is a fir branch with a snow cap and a hanging bauble; winter is a snowflake; Valentine a heart; spring a flower; summer a sun; autumn a leaf; Halloween a pumpkin.
- The hanging charm sways on its own and reacts to the pointer. Click the branch or the charm to expand the island again (same as clicking the old strip).
- Existing `snowflake` values in `settings.json` are rewritten to `seasonal` on load.

## Also in this release

- **Events.NewYear** (default on) draws New Year decor on the island: garland lights, snow on the corners and lower edge, snowflakes, a tree, and a gift. Compact, expanded, and the leftover fir branch all use the same setting.
- Microphone activity is detected on a background WASAPI/ConsentStore scan. The island no longer blocks the UI thread, and the indicator appears without clicking the island.
- Capture detection no longer depends on `IAudioMeterInformation::GetPeakValue`, so muted or silent microphones still show and leftover Chrome sessions stay hidden after recording stops.
- The microphone indicator is a DPI-scaled vector glyph with a short entrance and exit animation.
- Windows notifications stay on the island until they are closed.
- The upgrade installer keeps existing desktop shortcuts in place, including OneDrive-redirected desktops, and updates their target without recreating the `.lnk` files.
- clangd / IDE parses without CMake `-D` flags: fallback `LUX_APP_VERSION_STR` in `settings_schema.h`, `lux_clangd_defs.h`, and `compile_flags.txt` (CMake `project(VERSION)` still overrides real builds). `scripts/_check-version-sync.ps1` keeps those literals in sync.
- Help text for auto-hide style and “show after auto-hide” matches the leftover marker (strip or seasonal).

## Stabilization carried from v1.2.6

- Cooperative worker shutdown (no `TerminateThread`); settings flush on `--quit` / WM_CLOSE before a last-resort installer `taskkill`.
- WASAPI mic ignores leftover inactive sessions; idle clock does not reserve unused privacy-dot space.
- Firefox bridge is an MV3 event page (`background.scripts`, Firefox 109+).

## Origin

The island implementation lives in `app/island.cpp` and is compiled into the application executable.

## What’s included

- Dynamic island overlay (media, volume, clipboard, battery, weather, calendar, system monitor, Bluetooth, DND, focus timer, lyrics)
- Seasonal or standard leftover marker after auto-hide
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
- `PRIVACY.md`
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
