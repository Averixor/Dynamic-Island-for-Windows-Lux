# Contributing

## Settings keys

`app/settings_schema.h` (`kSettingSchema`) is the **single source of truth** for user settings.

Any new key must:

1. Be added to `kSettingSchema` (type, default, group, enums if needed).
2. Be read in `island.cpp` `LoadSettings()` **only** via `AppSettingGetInt` / `GetStringSettingCopy` (→ SettingsStore), never hard-coded `?? 1`.
3. Get EN/UK/RU labels in `app/settings_ui_loc.h` (`SettingLabel` / enum labels). Dialog rows are schema-driven — do not add one-off controls that bypass the schema.
4. Get EN/UK/RU help in `scripts/_gen_setting_help.py`; regenerate with `python scripts/_gen_setting_help.py`. CI checks the generated file and labels. `--test-json` checks the generated loader key inventory and translated labels/help. If a consumer changes location, update `app/cmake/SettingsReadCoverage.cmake`.
5. Treat OS-backed toggles specially when needed (example: `General.LaunchAtStartup` ↔ `app/autostart.*` / HKCU Run).

If the dialog and `LoadSettings` disagree, the schema was skipped.

Settings dialog: **Apply** / **OK** write store + reload (dirty `runtime.json` is flushed first so drag/pin survive). **Apply** refreshes the dialog baseline. **Cancel** restores UI to that baseline and closes (keeps already-applied disk). Escape / title-bar close also leave applied settings. **Reset to defaults** rebuilds settings from the schema, clears runtime.json, and disables autostart.

## Workers / smoke

Background threads and LL hooks must start only from `IslandRuntimeStart` → `StartThreads` (gated by `LuxShouldStartWorkers` / `--no-workers`).

Threads created outside `StartThreads` are invisible to `--smoke-test` Uninit waits — do not add them without extending smoke.

```bat
app\build.bat
```

Smoke flags and exit codes: [app/README.md](app/README.md).

## Version & resources

- App version: `project(DynamicIslandLux VERSION …)` in `app/CMakeLists.txt` is the source of truth. Packaging/installer read it via `scripts/_version.cmd`.
- Real MSVC builds always pass `-DLUX_APP_VERSION_STR` from CMake. clangd has no compile_commands from the VS generator, so `app/settings_schema.h`, `app/media_desktop_rate.cpp`, `app/lux_clangd_defs.h`, `.clangd`, `compile_flags.txt`, and `.vscode/c_cpp_properties.json` keep a matching fallback literal. `scripts/_check-version-sync.ps1` fails if those drift. `scripts\build-release.bat` only bumps CMake + the `RELEASE_NOTES.md` heading/date — update the fallbacks and `app/README.md` yourself before commit.
- GitHub tag/release for a new version is `v` + CMake VERSION. `scripts\release.bat` builds the **already committed** version (does not increment).
- Do not hand-edit `version.gen.rc` / `resources.gen.rc`. The manifest embedded in the exe is generated from `DynamicIslandLux.manifest.in` (there is no checked-in manifest). Edit the `*.in` templates (`version.rc.in`, `resources.rc.in`, `DynamicIslandLux.manifest.in`) and `app.ico`.

## Code signing (Authenticode)

GitHub downloads carry Mark of the Web. Windows SmartScreen (“Windows protected your PC”) stays until the **installer and the app exe** are signed with a **CA-issued** code signing certificate. A self-signed PFX does not remove that dialog for other PCs.

Typical sources: [Azure Trusted Signing](https://learn.microsoft.com/en-us/azure/trusted-signing/how-to-signing-integrations), OV/EV from a public CA, or [SignPath Foundation](https://signpath.org/) for this public GPL repo. **GitHub releases are not SignPath-signed until the Foundation approves the project and `.github/workflows/release.yml` actually submits a build.** Identity checks on the publisher are required; the repo cannot mint a trusted key.

Intended SignPath layout (inactive until org id + API token exist): [`.signpath/README.md`](.signpath/README.md). CI uses GitHub-hosted `windows-latest` only for those jobs.

Set **before** `scripts\make-release-assets.bat` / `scripts\make-installer.bat` only after you have a real certificate file (the `C:\path\codesign.pfx` line in docs is a placeholder):

| Variable | Meaning |
| --- | --- |
| `LUX_PFX_PATH` + `LUX_PFX_PASSWORD` | PKCS#12 file |
| `LUX_SIGN_THUMBPRINT` | SHA1 of a Code Signing cert in `CurrentUser\My` |
| `LUX_AZURE_SIGN_DLIB` + `LUX_AZURE_SIGN_METADATA` | Azure Trusted Signing `signtool` dlib + JSON |
| `LUX_SIGN_REQUIRED=1` | Packaging fails if the files stay unsigned |
| `LUX_SIGN_SKIP=1` | Do not sign even when a cert is present |

`scripts\_sign.ps1` signs with SHA256 + timestamp (`signtool.exe` from the Windows SDK) for a **local** CA PFX. Never commit `.pfx` / `.p12`. GitHub Actions stays unsigned until SignPath variables/secrets are set (see `.signpath/README.md`).

## Spellcheck

UI / loc tokens live in `dictionaries/lux-ui.txt` (cspell). After adding visible strings, run cspell or append unknown words there.

## Legacy body

`app/island.cpp` is the island implementation TU. Keep it; do not delete as junk.

## License

By submitting a contribution, you license your contribution under
[GNU GPL version 3 only](LICENSE), unless an applicable existing license permits
its inclusion in the GPL-covered combined work. Submit material you have the
right to license and retain any required third-party notices.
See [LICENSE-MIT](LICENSE-MIT) and [NOTICE](NOTICE) for existing MIT material.
