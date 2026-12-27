# Dynamic Island Lux · команды PowerShell

Команды рассчитаны на Windows x64. Остров собирается из `app` через CMake и MSVC. Все примеры ниже выполняй из корня репозитория (в терминале, открытом в папке проекта).

## Быстрая сборка установщика и Portable

Команда ниже автоматически увеличивает последнюю часть версии, например `1.2.6 → 1.2.7 → 1.2.8`. Она пропускает номера, для которых уже есть папка в `dist` или локальный Git-тег, запускает пять проверок и собирает установщик и Portable. Предыдущие комплекты сохраняются. Команда не создаёт тегов и ничего не публикует.

```powershell
.\scripts\build-release.bat
```

Готовые файлы лежат в `dist\v<версия>`, журнал упаковки — в `build_release.log`. Новый номер сохраняется в `app\CMakeLists.txt`, заголовок и дата обновляются в `RELEASE_NOTES.md`. Fallback `LUX_APP_VERSION_STR` (clangd / `settings_schema.h` / `lux_clangd_defs.h` / `.clangd` / `compile_flags.txt` / `c_cpp_properties.json`) и строка в `app/README.md` скрипт **не** трогает — перед коммитом выровняй их вручную, иначе `scripts/_check-version-sync.ps1` упадёт. Если сборка, проверка или упаковка возвращает ошибку, скрипт восстанавливает прежние значения. Для повторной упаковки той же версии см. раздел 5.

## 1. Пересобрать установщик текущей версии

Скопируй весь блок. Он загружает функцию `Build-Lux`, проверяет код завершения каждого шага и открывает папку с готовым установщиком. Установка запускается отдельно. Если запущена именно копия из `build\Release`, закрой её перед сборкой, чтобы освободить EXE.

```powershell
. .\scripts\LuxBuild.ps1
Build-Lux
$exe = Join-Path $PWD 'build\Release\Dynamic Island Lux.exe'
$version = (Get-Item -LiteralPath $exe -ErrorAction Stop).VersionInfo.FileVersion
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\test-app.ps1 -Path $exe
if ($LASTEXITCODE) { throw 'Application checks failed' }

.\scripts\make-installer.bat
if ($LASTEXITCODE) { throw 'Installer build failed' }
$out = ".\dist\v$version"
$setup = Join-Path $out "DynamicIslandLux-$version.exe"
$setupFile = Get-Item -LiteralPath $setup -ErrorAction Stop
$hash = (Get-FileHash -LiteralPath $setupFile.FullName -Algorithm SHA256).Hash
if (!(Select-String -LiteralPath "$out\SHA256SUMS.txt" -SimpleMatch "$hash  $($setupFile.Name)")) {
    throw 'Installer SHA256 mismatch'
}
$setupFile.FullName
Invoke-Item $setupFile.DirectoryName
```

Для установки выполни в том же окне PowerShell следующую команду.

```powershell
Start-Process -FilePath $setup
```

Установщик заменяется при каждой повторной упаковке этой версии. `make-installer.bat` запускает сборку приложения только при отсутствии EXE. После правок исходников выполняй весь блок выше.

## 2. Повседневная сборка

Загрузи `Build-Lux` из `scripts\LuxBuild.ps1` один раз в каждом новом окне PowerShell. В начале второй строки стоят две точки с пробелом между ними. Первая загружает функцию в текущую сессию.

```powershell
. .\scripts\LuxBuild.ps1
Build-Lux
```

| Команда | Что получится |
| --- | --- |
| `Build-Lux` | Обычная Release для установки |
| `Build-Lux -Clean` | Полная пересборка Release |
| `Build-Lux -Debug` | Отладочный EXE в `build\Debug` |
| `Build-Lux -Debug -Clean` | Полная пересборка Debug |

Функция ищет CMake в кэше проекта, PATH, стандартных каталогах и через `vswhere.exe`. Генератор выбирается по версии Visual Studio (2022 или 2026; для 2026 требуется CMake 4.2+). При переходе между генераторами переименуй или удали старую папку `build`. При ошибке или расхождении версий функция прерывает выполнение.

`Build-Lux` компилирует текущий номер из `app\CMakeLists.txt`. Для следующей версии запускай `.\scripts\build-release.bat`.

**Когда меняешь версию или шаблоны**, запускай `Build-Lux`. Локальная цель Visual Studio `ZERO_CHECK` отслеживает `CMakeLists.txt`, `version.rc.in`, `resources.rc.in` и `DynamicIslandLux.manifest.in`. Это можно проверить в `build\CMakeFiles\generate.stamp.depend`. Команда `--build` может сама запустить переконфигурацию, если изменение обнаружено. Явная конфигурация в `Build-Lux` выполняется при каждом запуске независимо от этой проверки.

### Пути для следующих разделов

После сборки Release выполни этот блок. Повтори его после смены версии, чтобы обновить пути.

```powershell
$exe = Join-Path $PWD 'build\Release\Dynamic Island Lux.exe'
$installed = Join-Path $env:LOCALAPPDATA 'DynamicIslandLux\Dynamic Island Lux.exe'
$version = (Get-Item -LiteralPath $exe -ErrorAction Stop).VersionInfo.FileVersion
$out = ".\dist\v$version"
$setup = Join-Path $out "DynamicIslandLux-$version.exe"
$cmake = (Select-String '^CMAKE_COMMAND:INTERNAL=' '.\build\CMakeCache.txt').Line.Split('=', 2)[1]
```

### Очистка без пересборки

Только если хочешь удалить результаты Release и оставить кэш CMake, выполни следующий блок. Для обычной работы достаточно `Build-Lux`. Для очистки с последующей сборкой есть `Build-Lux -Clean`.

```powershell
& $cmake --build build --config Release --target clean
if ($LASTEXITCODE) { throw 'Clean failed' }
```

### Сборка текущей версии штатным BAT-файлом

Сценарий собирает Release и проводит пять проверок. Установленный остров можно оставить запущенным. Закрой копию из `build\Release`, если она работает. Если CMake отсутствует в PATH и стандартных каталогах, сценарий ищет его в Visual Studio через `vswhere.exe`.

```powershell
.\app\build.bat
```

## 3. Запуск и управление

Выбери одну копию. Установленная версия и сборка из проекта используют один обычный экземпляр на пользователя в сеансе Windows. Для открытия настроек и выхода вызывай тот же EXE, который уже работает. Если запущена старая версия, сначала закрой её через значок в трее или `--quit`.

```powershell
Get-Process 'Dynamic Island Lux' -ErrorAction SilentlyContinue | Select-Object Id, Path, Responding
& $installed
& $installed --settings
& $installed --quit
```

Запуск из проекта без изменения записи автозагрузки и запуск отдельной portable-сборки.

```powershell
& $exe --no-autostart
& $exe --settings --no-autostart
& $exe --quit
& '.\build\Debug\Dynamic Island Lux.exe' --no-autostart
& "$out\DynamicIslandLux-Portable-$version.exe" --no-autostart
```

### Все параметры EXE

| Параметр | Действие |
| --- | --- |
| Без параметров | Запустить остров или показать уже работающий |
| `--settings` | Открыть настройки |
| `--quit` | Попросить работающую копию завершиться |
| `--minimized` или `--startup` | Запустить в трее со скрытым островом |
| `--no-tray` | Запустить без значка в трее. В обычном режиме вместе с `--minimized` остров останется видимым |
| `--no-autostart` | Пропустить синхронизацию автозагрузки при этом запуске. Сохранённое значение останется прежним |
| `--enable-autostart` | Сохранить включённую автозагрузку и обновить запись Windows. Применяй при запуске установленной копии, когда остров закрыт |
| `--no-workers` | Пропустить запуск фоновых обработчиков |
| `--ephemeral` | Временный режим без сохранения настроек и файлового журнала, без трея и синхронизации автозагрузки |
| `--log-level=debug` | Минимальный уровень журнала. Доступны `debug`, `info`, `warn`, `error` |
| `--test-json` | Проверить настройки, темы, окно настроек, медиамост, зоны острова и таймер скрытия, затем выйти |
| `--smoke-test` | Проверить отрисовку кадра, запуск и остановку фоновых обработчиков. С `--no-workers` проверка идёт без них |
| `--smoke-timeout-ms=15000` | Лимит ожидания остановки фоновых потоков в тесте, по умолчанию 10000 мс |
| `--backdrop=blur` | Выбрать фон при `--smoke-test` с обработчиками. Схема допускает `none`, `blur`, `acrylic`, `mica`, `solid`. Для постоянного изменения используй настройки |

Диагностические примеры для отдельного запуска, когда обычный экземпляр закрыт.

```powershell
& $exe --ephemeral --settings
& $installed --log-level=debug --no-autostart
& $installed --minimized
& $installed --enable-autostart
```

Горячие клавиши по умолчанию — **Ctrl + Alt + D** скрывает или показывает остров, **Ctrl + Alt + Пробел** запускает быстрый поиск. Комбинации можно переназначить в настройках.

## 4. Проверки по отдельности

После раздела 2 определи функцию один раз. Она дожидается завершения графического приложения и показывает код результата.

```powershell
function Test-LuxRun([string]$Options) {
    $p = Start-Process -FilePath $exe -ArgumentList $Options -Wait -PassThru -WindowStyle Hidden
    Write-Output "$Options -> $($p.ExitCode)"
    if ($p.ExitCode -ne 0) { throw "Failed $Options" }
}
Test-LuxRun '--test-json'
Test-LuxRun '--smoke-test --no-workers'
Test-LuxRun '--smoke-test'
Test-LuxRun '--smoke-test --backdrop=none'
Test-LuxRun '--smoke-test --backdrop=blur'
Test-LuxRun '--smoke-test --backdrop=acrylic'
Test-LuxRun '--smoke-test --backdrop=mica'
Test-LuxRun '--smoke-test --backdrop=solid --smoke-timeout-ms=15000'
```

| Код приложения | Значение |
| --- | --- |
| 0 | Успех |
| 1 | Ошибка запуска или инициализации |
| 2 | Фоновый поток не завершился вовремя |
| 3 | Ошибка отрисовки кадра |
| 4 | Не прошла встроенная самопроверка `--test-json` |

## 5. Упаковка, версия и контрольные суммы

### Пересобрать приложение и упаковать установщик без повышения версии

Выполни блок целиком в PowerShell. При ошибке конфигурации, сборки или несовпадении версий выполнение остановится до запуска Inno Setup. Полный цикл с тестами приведён в разделе 1.

```powershell
. .\scripts\LuxBuild.ps1
Build-Lux
$exe = Join-Path $PWD 'build\Release\Dynamic Island Lux.exe'
$version = (Get-Item -LiteralPath $exe -ErrorAction Stop).VersionInfo.FileVersion
.\scripts\make-installer.bat
if ($LASTEXITCODE) { throw 'Installer build failed' }
$out = ".\dist\v$version"
$setup = Join-Path $out "DynamicIslandLux-$version.exe"
Get-Item -LiteralPath $setup -ErrorAction Stop | Select-Object FullName, LastWriteTime
```

Чтобы установить эту сборку, отдельно выполни `Start-Process -FilePath $setup`.

### Что делают скрипты

Оба скрипта упаковки вызывают `scripts\_check-version.ps1` до изменения `dist`. Значения `FileVersion` и `ProductVersion` в Release должны точно совпасть с номером из `app\CMakeLists.txt`. При несовпадении выполни `Build-Lux` и повтори упаковку. Если исходники изменились без смены номера, проверка версии этого не обнаружит. Перед упаковкой запускай сборку даже при прежней версии.

| Команда | Результат |
| --- | --- |
| `.\scripts\make-installer.bat` | Собрать установщик Inno Setup 6 или 7 из Release и обновить его строку в `SHA256SUMS.txt`. Portable остаётся прежним |
| `.\scripts\make-release-assets.bat` | **Удалить и пересоздать папку текущей версии в dist**. Скопировать Release в Portable, подготовить документы и хеши, вызвать сборку установщика. Предварительно собери Release |
| `.\scripts\build-release.bat` | Автоматически повысить номер и собрать новый комплект с тестами |
| `.\scripts\release.bat` | Проверить ветку main, изменения отслеживаемых файлов, отсутствие тега и наличие версии в RELEASE_NOTES.md. Заново собрать уже зафиксированную версию без повторного повышения. Команды создания и отправки тега только выводятся |
| `.\scripts\_sign.ps1` | Authenticode (`signtool`). Без сертификата УЦ упаковка **не** подписывает файлы (exit 2). SmartScreen на загрузках с GitHub от этого не исчезает |

Подпись не вшивается «ключом в исходники». Нужен сертификат code signing, выпущенный УЦ (Azure Trusted Signing, OV/EV, SignPath OSS). Перед упаковкой:

```powershell
$env:LUX_PFX_PATH = 'D:\secrets\averixor-codesign.pfx'   # реальный файл, не пример
$env:LUX_PFX_PASSWORD = 'пароль_от_pfx'
$env:LUX_SIGN_REQUIRED = '1'
```

Либо `LUX_SIGN_THUMBPRINT` для сертификата в `Cert:\CurrentUser\My`. Файлы `.pfx` в git не класть. Подробности: [CONTRIBUTING.md](CONTRIBUTING.md).

Перед публикацией проверь описание изменений в `RELEASE_NOTES.md`. Версию приложения, Portable и установщика можно сверить следующими командами.

```powershell
Select-String -SimpleMatch 'project(DynamicIslandLux VERSION' .\app\CMakeLists.txt
Select-String -Pattern 'FileVersion|ProductVersion' .\build\version.gen.rc
cmd.exe /d /c 'call scripts\_version.cmd && set VER'
(Get-Item -LiteralPath $exe).VersionInfo | Select-Object FileVersion, ProductVersion
Get-ChildItem $out
Get-Content "$out\SHA256SUMS.txt"
Get-FileHash "$out\*.exe" -Algorithm SHA256
(Get-FileHash $exe).Hash -eq (Get-FileHash "$out\DynamicIslandLux-Portable-$version.exe").Hash
```

Если Portable для этой версии ещё не создан, пропусти последнюю строку. Одинаковый номер версии не гарантирует одинаковое содержимое файлов. Последняя строка выдаёт `True`, когда portable-копия и текущий Release побайтно одинаковы. Проверить все записи из файла сумм можно так.

```powershell
foreach ($line in Get-Content "$out\SHA256SUMS.txt") {
    if ($line -notmatch '^([0-9a-f]{64})\s+(.+)$') { throw "Invalid checksum line $line" }
    $expected = $Matches[1]
    $name = $Matches[2]
    $actual = (Get-FileHash -LiteralPath (Join-Path $out $name) -ErrorAction Stop).Hash
    if ($actual -ne $expected) { throw "Mismatch $name" }
    Write-Output "OK $name"
}
```

Служебные скрипты упаковки вызываются автоматически. `_version.cmd` задаёт переменную VER внутри cmd, `_sha256.cmd` задаёт SHA256_HEX, а `_sha256.ps1` записывает хеш в отдельный файл.

```powershell
cmd.exe /d /c "call scripts\_sha256.cmd `"$setup`" && set SHA256_HEX"
.\scripts\_sha256.ps1 -Path $setup -OutFile "$env:TEMP\DynamicIslandLux.sha256"
```

## 6. Настройки, журналы и удаление

```powershell
$data = Join-Path $env:APPDATA 'DynamicIslandLux'
$local = Join-Path $env:LOCALAPPDATA 'DynamicIslandLux'
Invoke-Item $data
Invoke-Item "$local\logs"
Get-Content "$local\logs\lux.log" -Tail 60
Get-Content "$local\logs\lux.log" -Tail 20 -Wait
```

`Ctrl + C` останавливает чтение журнала в реальном времени. Для резервной копии закрой остров, затем выполни следующие команды.

```powershell
$backup = Join-Path $env:USERPROFILE ("DynamicIslandLux-" + (Get-Date -Format 'yyyyMMdd-HHmmss') + '.zip')
Compress-Archive -LiteralPath "$data\settings.json","$data\runtime.json" -DestinationPath $backup
$backup
```

Открыть настройки в Блокноте или запустить мастер удаления установленной копии можно по отдельности. Сохрани нужные настройки перед удалением. В мастере есть опция очистки пользовательских данных. Параметр `/DELETEUSERDATA=1` при тихом удалении запрашивает их очистку.

```powershell
notepad.exe "$data\settings.json"
```

```powershell
Start-Process "$local\unins000.exe"
```

## 7. Разработка, подсказки и расширение YouTube

Первая команда печатает количество и список ключей настроек. Вторая **перезаписывает** `app\settings_ui_help.inc.h` на основе схемы и текстов из генератора. Выполняй её после редактирования подсказок.

```powershell
python .\scripts\_extract_keys.py
python .\scripts\_gen_setting_help.py
git diff -- app/settings_ui_help.inc.h
```

Проверки расширения из `.github/workflows/ci.yml` требуют Node.js.

```powershell
node --check extensions/youtube-bridge/content.js
node --check extensions/youtube-bridge/background.js
node --check extensions/youtube-bridge/popup.js
node -e "for (const n of ['manifest.json','manifest.firefox.json']) { const m=JSON.parse(require('fs').readFileSync('extensions/youtube-bridge/'+n,'utf8')); if(m.manifest_version!==3) throw new Error(n); }"
```

Проверка состояния репозитория перед релизом.

```powershell
git status --short
git branch --show-current
git diff --check
git diff --cached --check
git tag --list 'v*' --sort=-version:refname
```

Если меняются параметры запуска, сверяйся с `ParseCommandLine` в `app/main.cpp`. Коды выхода описаны в `app/main.h`, настройки и сочетания клавиш — в `app/settings_schema.h`.
