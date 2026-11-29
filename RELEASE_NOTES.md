# Dynamic Island for Windows Lux — v1.2.1

Windows application release.

- **Tag line:** `v1.2.1` (preparation — tag not created yet)
- **Date:** 2026-11-29

These notes describe the prepared 1.2.1 artifacts. The git tag is the source of truth once it is created on the release commit; do not paste a commit hash here before tagging.

## Highlights since v1.2.0

- **Performance profiles** — tunable performance modes for smoother idle and under-load behavior
- **DPI / display reclamp + flicker mitigations** — safer display/DPI reclamping; DComp, `SetWindowPos`, and acrylic path tweaks to reduce flicker on monitor / scale changes
- **Network hardening** — timeouts, retry, cancel, and response cache for weather / lookup / related HTTP paths
- **Weather IP geolocation opt-in** — blank city uses IP-based location only when “Allow IP-based weather when city is blank” is enabled
- **Uninstall consent for user data** — settings, runtime, and logs are kept by default; wipe only if the user checks the uninstall option or passes `/DELETEUSERDATA=1`
- **Autostart hygiene** — installer / app Run value handling remains aligned (`HKCU` Run + StartupApproved; `--enable-autostart` on first launch)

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

See `app/README.md` → **Known limitations**. Dual-monitor soak and live dual-install update from 1.2.0 are not part of this artifact-preparation pass.

## Attachments (GitHub Release)

- `DynamicIslandLux-Setup-1.2.1.exe` (Inno Setup, per-user, no admin; same AppId / `UsePreviousAppDir=yes` for in-place update)
- `Dynamic Island Lux.exe` (portable Release x64, `/MT`)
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

Verify Properties → Details on the exe shows **File version 1.2.1**, CompanyName Dynamic Island Lux, ProductName Dynamic Island for Windows Lux.
