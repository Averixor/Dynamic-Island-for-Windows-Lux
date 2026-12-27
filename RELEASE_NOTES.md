# Dynamic Island for Windows Lux — v1.2.6

- **Date:** 2026-12-27

## Stabilization since v1.2.5

- Fixed the single-instance mutex so `ERROR_ALREADY_EXISTS` is captured immediately after `CreateMutexW`.
- Media-like bridge and desktop-rate workers stop cooperatively (close listen socket / cancel WinHTTP / set stop + event). A hung worker is left running so Start will not overlap; `TerminateThread` is not used.
- Desktop-rate wake events are signaled under the same lock that closes the event handle. Settings flush to disk on `--quit` / WM_CLOSE / logoff before Uninit, so an installer last-resort `taskkill` does not drop `settings.json`.
- Idle clock and collapsed media titles no longer reserve space for unused privacy dots; mic/camera stay on the status pill.
- Left notices keep a 72px minimum when the right status pill is visible.
- Settings reset refreshes the open dialog language; weather, media-bridge, and calendar child controls follow their parent toggles.
- Adaptive and auto accent previews follow wallpaper sampling and the island fallback palette.
- WASAPI mic detection ignores leftover inactive sessions with peak 0, while live capture still lights the indicator.
- Logging, autostart path compare, overlay paint/resize, loopback listen, token flush, and settings Escape/close handling are more reliable.
- Size scale and target FPS are clamped on save; Ukrainian volume-step label and settings help text were corrected.
- Removed leftover .NET template files and the duplicate PowerShell commands text; ignore rules cover those artifacts.
- Firefox bridge uses an MV3 event page (`background.scripts`, Firefox 109+); Chromium keeps `service_worker` in its own manifest.
- Installer waits longer for `--quit` (which flushes AppData settings) and only `taskkill`s if the exe is still locked. Leftover cleanup no longer deletes unknown files in the install folder. User data is not under `{app}`.
- Portable installs should not live in the installer directory.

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
