# Dynamic Island Lux

Win32-застосунок для Windows 10/11. Працює як самостійний процес із власними налаштуваннями, системним треєм та автозапуском.

Код острова міститься в `app/island.cpp` і збирається безпосередньо у виконуваний файл застосунку. Налаштування та життєвий цикл належать самому застосунку.

Мережеві запити (wttr.in, lrclib.net, dictionaryapi.dev, Wikipedia, Wiktionary): [PRIVACY.md](../PRIVACY.md). Вразливості: [SECURITY.md](../SECURITY.md). Підпис SignPath у CI: [`.signpath/README.md`](../.signpath/README.md) — поточні релізи **не** підписані, доки Foundation не схвалить проєкт.

## Збірка

Потрібні Visual Studio 2022 або 2026 (C++ Desktop) і CMake ≥ 3.20 (CMake ≥ 4.2 для Visual Studio 2026).

```bat
app\build.bat
```

Для нового локального випуску запустіть `scripts\build-release.bat`. Він автоматично збільшує останнє число версії та збирає інсталятор і Portable. `app\build.bat` та `scripts\release.bat` зберігають поточний номер.

Версія = `project(DynamicIslandLux VERSION …)` у `CMakeLists.txt`.  
Пакування/інсталер читають її через `scripts\_version.cmd` (не дублювати вручну).  
clangd без compile_commands від VS-генератора: fallback `LUX_APP_VERSION_STR` у `settings_schema.h`, `media_desktop_rate.cpp`, `lux_clangd_defs.h`, `.clangd`, `compile_flags.txt`, `.vscode/c_cpp_properties.json`. `scripts/_check-version-sync.ps1` тримає їх однаковими. CMake `-D` завжди перекриває збірку.

VERSIONINFO (`FileVersion` / `ProductVersion` / `CompanyName` / `ProductName`) генерується з `project(VERSION …)` через `version.rc.in` → `version.gen.rc`.  
Маніфест + іконка: `resources.rc.in` → `resources.gen.rc` (`DynamicIslandLux.manifest.in`, `app.ico`). Не компілювати `resources.rc` вручну.

Результат: `build\Release\Dynamic Island Lux.exe` (прапорці `--smoke-test` / `--test-json` доступні в **Release**, не лише Debug).

## Запуск

```bat
build\Release\Dynamic Island Lux.exe
build\Release\Dynamic Island Lux.exe --settings
build\Release\Dynamic Island Lux.exe --minimized
build\Release\Dynamic Island Lux.exe --test-json
build\Release\Dynamic Island Lux.exe --smoke-test --no-workers
build\Release\Dynamic Island Lux.exe --smoke-test
build\Release\Dynamic Island Lux.exe --smoke-test --backdrop=blur
build\Release\Dynamic Island Lux.exe --smoke-test --backdrop=acrylic
build\Release\Dynamic Island Lux.exe --log-level=debug
```

| Flag | Effect |
| --- | --- |
| `--smoke-test` | Ephemeral run; frame proof then exit (workers start unless `--no-workers`) |
| `--no-workers` | No threads/hooks (CI with `--smoke-test`) |
| `--test-json` | SettingsStore JSON round-trip, then exit |
| `--settings` | Open settings (IPC to existing instance, or become primary) |
| `--minimized` / `--startup` | Tray only; island hidden (HKCU Run uses `--minimized`) |
| `--no-tray` | Skip tray icon. Combined with `--minimized`, the island stays visible so the process can still be closed |
| `--no-autostart` | Do not refresh HKCU Run on this launch |
| `--enable-autostart` | Persist `General.LaunchAtStartup` and rewrite the Run value (installer) |
| `--quit` | Ask the running instance to exit |
| `--ephemeral` | No settings/log file I/O |
| `--backdrop=none\|blur\|acrylic` | Override backdrop for this run (`Appearance=auto` + `Themes=…`) |
| `--smoke-timeout-ms=N` | Smoke wait (default 10000) |
| `--log-level=error\|warn\|info\|debug` | Min log level |

### Exit codes (`LuxExitCode`)

| Code | Meaning |
| --- | --- |
| 0 | OK |
| 1 | Init failure |
| 2 | Worker stuck on Uninit |
| 3 | Smoke frame failure |
| 4 | `--test-json` failed |

`--backdrop=` відсутній → схема: `Appearance.BackdropMaterial=auto`, `Themes.BackdropMaterial=acrylic` (ефективно acrylic).  
Лог: `backdrop: source=schema|flag appearance=… themes=… effective=…`.

`app.version` у `settings.json` оновлюється **лише якщо змінився** (не перезаписує файл щосесії).

Після idle auto-hide лишається позначка: `Behavior.AutoHideStyle` `strip` (тонка смужка) або `seasonal` (дефолт; дата: New Year 15.12–8.01 ялинка+сніг+іграшка, зима сніжинка, Valentine серце, весна квітка, літо сонце, осінь листок, Halloween гарбуз). Клік по гілці/іграшці або смужці розкриває острів. `snowflake` у JSON переписується на `seasonal`. `Behavior.ExpandMode` дефолт `both`; `Behavior.UnhideOnHover` дефолт увімкнено.

## Like / Dislike

The expanded player’s Like and Dislike buttons follow the active SMTC source. A browser session uses `extensions/youtube-bridge` on `127.0.0.1` (setting `Modules.MediaLikeBridgePort`, default 18473). YouTube Music desktop apps can use their loopback APIs (Pear Desktop `127.0.0.1:26538`, YTMDesktop Companion Server `127.0.0.1:9863`). Spotify, TIDAL, Deezer, Apple Music, and Chrome/Edge YouTube Music windows are driven with UI Automation on a background thread, with no extra plugin. The master switch stays `Modules.MediaLikeBridge`.

**YTMDesktop v2** (`youtube-music-desktop-app.exe`): enable **Settings → Integrations → Companion Server**, then approve the one-time Lux authorization prompt. The token is stored in `%AppData%\DynamicIslandLux\ytmdesktop_v2_token.txt`. Electron disables the renderer accessibility tree by default, so UI Automation alone cannot drive Like/Dislike in YTMDesktop v2 when Companion Server is off.

## Known limitations

- **`SetWindowCompositionAttribute` (WCA)** — недокументований API. На майбутніх збірках Win11 accent може зникнути без попередження. Fallback = backdrop `none`, не crash (Warn у лозі).
- **LL-хук** `WH_MOUSE_LL` (mouse-wake) може блокуватись антивірусом/EDR. Caps/Num читаються через `GetAsyncKeyState` без `WH_KEYBOARD_LL`. Quick Lookup / Hide-Show = `RegisterHotKey` (`MOD_NOREPEAT`).
- **Autostart** (`HKCU\…\Run` + `StartupApproved\Run`) — Group Policy може зробити toggle no-op. Disable у Task Manager зберігається. Інсталятор пише `--enable-autostart`; перший запуск без `settings.json` приймає вже існуючий Run. `StalePath` переписує шлях на поточний exe. Uninstall завжди видаляє обидва значення; папки `%AppData%\DynamicIslandLux\` / `%LocalAppData%\DynamicIslandLux\` чистяться лише якщо користувач позначив wipe (або `/DELETEUSERDATA=1`).
- **`Local\` mutex** — per-session; у RDP з кількома сесіями кожна має свій екземпляр (свідомо). Самоперевірки мають окремий mutex, тому встановлений острів можна залишити запущеним. Перед збиранням закрийте копію з `build\Release`.
- **Dual-monitor / dual-install** — automated release pass does not cover dual-monitor soak or a live 1.2.0→current dual-install update; verify manually when needed.
- **Мінімальна ОС:** Win10 **1809+** (SMTC + WCA); Win11 для acrylic backdrop.
- **Runtime:** Release links `/MT` — no Visual C++ redistributable required for portable or installed builds.

## Acceptance перед тегом (версія = `project(VERSION)` у `CMakeLists.txt`, зараз **1.2.10**)

### Автоматичні (`app\build.bat`)

- [ ] `--smoke-test --no-workers` → exit 0
- [ ] `--smoke-test` → exit 0, лог `source=schema` / `appearance=auto` / `themes=acrylic` / `effective=acrylic`
- [ ] `--smoke-test --backdrop=blur` → exit 0
- [ ] `--smoke-test --backdrop=acrylic` → exit 0
- [ ] `--test-json` → exit 0 (включно UTF-8 BOM і `\u` escapes)
- [ ] Дві послідовні `--smoke-test` → друга не падає на mutex

### Холодний старт (CI не покриває — обовʼязково перед тегом)

1. **Чистий старт:** видалити `%AppData%\DynamicIslandLux\` → запуск без аргументів → пігулка; `settings.json` + `runtime.json` валідні; без `.tmp`; лог без Error.
2. **Зміна + рестарт:** змінити Backdrop / QuickLookup / Language → OK → exit з трею ≤1 s (`worker … stopped`) → знову запуск → зміни на місці; `LastWriteTime` не стрибає без змін.
3. **Cancel:** діалог → змінити → Cancel → UI до baseline (відкриття або після Apply) і закриття; диск лишає вже застосоване Apply/OK. Escape теж не відкочує Apply.
4. **Reset defaults:** Settings → Reset → Yes → схема + drag offsets 0; автозапуск вимкнено.
5. **Пошкоджений JSON:** обрізати `settings.json` → запуск → Warn, файл → `settings.json.bad`, новий валідний з дефолтами, без крашу. UTF-8 BOM (Блокнот) **не** вважається corrupt.
6. **Read-only (опційно):** `attrib +R settings.json` → OK у діалозі → Warn, зміни в памʼяті, без крашу.
7. **Другий екземпляр:** повторний `.exe` → ≤1.5 s exit, без другого трею.
8. **`--settings` після Task Manager kill** → новий primary + діалог.

Release: Info-лог за замовчуванням; Debug лише з `--log-level=debug`.

### Ручні (~10 хв)

Див. попередній чекліст: пігулка, media, weather, lookup, backdrop+DPI, file tray, game overlay, мови, settings OK/Apply/Cancel/Reset, autostart + Task Manager Disable, `--settings` IPC, чистий exit, лог без зайвих Error.

### Тег (жорсткий порядок)

```bat
scripts\release.bat
```

Еквівалент вручну — **лише в цьому порядку** (інакше SHA256SUMS застаріє):

1. `app\build.bat` — Release + smoke (exit ≠ 0 → стоп)
2. Cold-start чекліст вище (corrupt JSON обовʼязково)
3. `scripts\make-release-assets.bat` — копіює **той самий** `.exe`, SHA256, VERSIONINFO≠`@PROJECT_VERSION@` (exit ≠ 0 → стоп)
4. Після перевірки скористайтеся командою створення тега, яку виводить `scripts\release.bat`.

Готові файли розташовані в `dist\v<версія>`.

## Архітектурні інваріанти

- Hotkey / PeekMessage / Unregister — **render-thread**
- Island layered; DwmBackdrop non-layered + WCA; Show → EnsureBehind; accent після SetWindowPos
- Settings Apply/OK → `SettingsStoreSaveUser` + reload (main) + `WM_APP_RELOAD_SETTINGS` (render); dirty `runtime.json` скидається на диск **перед** reload, щоб не затерти drag/pin
- Cancel без Apply = no write / no reload; Cancel після Apply лишає вже записане
- Custom settings dialog (не PROPSHEET)
- Schema (`settings_schema.h`) = єдине джерело ключів — див. `/CONTRIBUTING.md`

## Дані

- `%AppData%\DynamicIslandLux\settings.json`
- `%AppData%\DynamicIslandLux\runtime.json`
- `%AppData%\DynamicIslandLux\storage`
- `%LocalAppData%\DynamicIslandLux\logs\lux.log`
