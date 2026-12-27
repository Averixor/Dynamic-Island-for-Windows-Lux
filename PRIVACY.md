# Privacy Policy

**Product:** Dynamic Island for Windows Lux  
**Publisher:** Averixor  
**Last updated:** 2026-12-27

This policy describes what the **application** sends off the machine. It matches the current source in `app/island.cpp`. Local settings, logs, and media control stay on your PC unless a feature below is enabled and used.

The project does not run its own analytics, crash reporter, or account service. There is no Lux cloud.

## Data stored on this computer

| Location | Contents |
| --- | --- |
| `%AppData%\DynamicIslandLux\settings.json` | User settings |
| `%AppData%\DynamicIslandLux\runtime.json` | Window position and other runtime state |
| `%AppData%\DynamicIslandLux\storage\` | App-owned data (for example File Tray) |
| `%AppData%\DynamicIslandLux\ytmdesktop_v2_token.txt` | YTMDesktop Companion token, only after you approve Lux in that app |
| `%LocalAppData%\DynamicIslandLux\logs\lux.log` | Rotating log. Track titles and weather city are written only at Debug level |

Uninstall removes the program and autostart. The folders above stay unless you check **Also delete my settings and user data**.

## Network requests (opt-in by feature)

All of these use HTTPS. The app sends a product User-Agent (`DynamicIsland/1.0` for weather, `DynamicIslandLux/<version>` for lyrics, `DynamicIslandLux/<version> QuickLookup` for lookup). It does not send your Windows account, email, or a Lux user id.

### Weather — wttr.in

Used only when the weather module is on.

- **With a city** in Settings: `GET https://wttr.in/<city>?format=j1&lang=<ui-language>`
- **Blank city:** the app does **not** call wttr.in unless you enable **Allow IP-based weather when city is blank**. That option lets wttr.in infer location from the connecting IP (`GET https://wttr.in/?format=j1&lang=…`).

Successful replies are cached in memory for 12 minutes. Failures keep the last good snapshot.

### Lyrics — lrclib.net

Used only when lyrics are enabled and the lyrics UI was shown recently.

The app queries `https://lrclib.net/api/get` and `/api/search` with the current SMTC **track name**, **artist**, optional **album**, and **duration**. That is the playing song from Windows, not a Lux account.

### Quick Lookup — dictionary, Wikipedia, Wiktionary

Used only when you run a lookup (hotkey / search).

| Service | What is sent |
| --- | --- |
| `https://api.dictionaryapi.dev/api/v2/entries/en/<word>` | The word (English dictionary) |
| `https://<lang>.wikipedia.org/api/rest_v1/page/summary/<title>` | The query, as a page title |
| `https://<lang>.wiktionary.org/api/rest_v1/page/definition/<word>` | The word |

`<lang>` follows Settings language (`uk`, `en`, `ru`, …), or the Windows UI language when language is Auto.

Those sites receive your IP and the query because that is how HTTPS works. Lux does not add extra profile fields.

## Stays on this computer (loopback)

These never leave the machine as Lux network calls:

- YouTube Like/Dislike **bridge** (`127.0.0.1`, default port 18473) and the companion browser extension
- Pear Desktop / YTMDesktop Companion APIs on `127.0.0.1`
- SMTC, UI Automation, WASAPI, calendar, clipboard, battery, Bluetooth, focus timer, File Tray

The browser extension talks to YouTube in the browser; that traffic is the browser’s, not Lux uploading your history.

## Third-party policies

wttr.in, lrclib.net, dictionaryapi.dev, Wikipedia, and Wiktionary have their own privacy policies. Lux cannot control how they log IPs or queries.

## Changes

The source tree is the source of truth. If a release adds a new host, this file is updated in the same change.

## Contact

Questions about this policy: [GitHub Issues](https://github.com/Averixor/Dynamic-Island-for-Windows-Lux/issues).  
Security issues: [SECURITY.md](SECURITY.md).
