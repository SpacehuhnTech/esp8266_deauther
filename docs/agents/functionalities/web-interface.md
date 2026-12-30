# Web interface

Part of the [Functionalities](../functionalities.md) index. The web interface is what starts the tests remotely: use it only against networks and devices you own or are authorized to test.

## What it does

The device runs its own access point and serves a small site from it; there is no station mode and no internet access. Every page drives the firmware through the same command line the serial port uses, so nothing in the web interface can do anything the serial command line cannot.

| Page | Summary |
|------|---------|
| [Disclaimer](web-interface/disclaimer.md) | The warning page the site opens on. |
| [Scan](web-interface/scan.md) | Access points, stations and saved names, with scanning and selection. |
| [SSIDs](web-interface/ssids.md) | The SSID list used by the beacon and probe tests. |
| [Attack](web-interface/attack.md) | Starts and stops the tests and shows their packet rates. |
| [Settings](web-interface/settings.md) | Every setting, plus save, reset, reboot and WiFi off. |
| [Info](web-interface/info.md) | Credits, acknowledgements and the licence. |

Each page file covers only what is specific to that page. The rest is described here.

## How to use it

- **Connecting.** SSID `AP_SSID` (`"pwned"`), password `AP_PASSWD` (`"deauther"`), hidden `AP_HIDDEN` (`false`); the channel comes from the [`channel`](../../../settings.md#channel) setting. The address is `WEB_IP_ADDR`: `192.168.4.1` for every board, except the `MALTRONICS` board, which overrides it to `192.168.4.2`. The mDNS name is `WEB_URL`: `deauth.me` by default, `deauther.tools` on that same board.
- **Starting and stopping.** `setup()` calls `wifi::startAP()` when the [`webInterface`](../../../settings.md#web-interface) setting is on. `WEB_ENABLED` is `true`, so this happens on every boot by default. Otherwise it is started with `startap` and stopped with `stopap` over the serial command line; see [serialcommands.md](../../../serialcommands.md#startap) for their arguments rather than repeating them here.
- **There is no display menu entry** for the web interface; `DisplayUI.cpp` has none.
- **Availability during a scan.** `wifi::update()` calls neither `server.handleClient()` nor `dns.processNextRequest()` while `scan.isScanning()`, so nothing is served during a scan. A sniffing scan also stops the access point itself, and `resumeAP()` brings it back once it ends. See the notes already in [scanning.md](scanning.md) and [packet-monitor.md](packet-monitor.md) instead of re-deriving them here.
- The [settings](web-interface/settings.md) page's **WiFi off** button runs `stopap` and tells the user a reboot is needed to reconnect.

## How it works

Four subsections, all from `esp8266_deauther/wifi.cpp` unless stated otherwise:

1. **The access point and the captive portal.** `wifi::startAP()` calls `softAPConfig`/`softAP`, starts a `DNSServer` on port 53 answering every query (`*`) with the device's own IP, and registers the mDNS name. With [`captivePortal`](../../../settings.md#captiveportal) on, `server.onNotFound` serves `index.html` for any unknown path instead of a 404; with it off, unknown paths get `404 FileNotFound`. `WEB_CAPTIVE_PORTAL` is `false`, so the portal is off by default.
2. **Where the files come from.** `USE_PROGMEM_WEB_FILES`, defined (and on) at the top of `esp8266_deauther/webfiles.h`, embeds every page, script, stylesheet and language file as a gzipped PROGMEM array. `sendProgmem()` serves them with `Content-Encoding: gzip` and `Cache-Control: max-age=3600`. The [`webSpiffs`](../../../settings.md#web-spiffs) setting switches to serving from LittleFS instead: `wifi::begin()` then calls `copyWebFiles()`, which calls `progmemToSpiffs()` once per embedded file to write any copy that is not already on `/web` out to LittleFS (a `force` parameter can overwrite existing copies too, though nothing in the firmware passes `true`). `handleFileRead()` resolves a requested path in this order: the path itself, the path plus `.gz`, the access point path (`/web`) plus the path, and that plus `.gz` — and it always computes the content type from the original, un-suffixed path, before any of those fallbacks run. `getContentType()` maps a plain extension to a MIME type, and a `download` argument forces `application/octet-stream`; a filename that itself already ends in `.gz` is stripped of the suffix and the remaining extension is matched, so requesting `/style.css.gz` directly gets `text/css` (an unknown extension gets `text/plain`).
3. **How pages talk to the firmware.** Pages have no JSON API: a page runs a `save <list>` command through `/run`, which writes a JSON file to LittleFS, then fetches that file. `attack.json` is the one exception, generated in memory by `Attack::getStatusJSON()` rather than saved to a file. `site.js` wraps every request in `getFile()`, an `XMLHttpRequest` with an 8 s default timeout, and paints the `#status` badge green, amber or red through `showMessage()`. `/run`'s own semantics are already documented in [command-line.md](command-line.md) — link it, do not repeat it.
4. **Translations.** Every translatable element carries a `data-translate` key. `loadLang()` fetches `/lang/default.lang`, a synthetic endpoint that resolves the [`lang`](../../../settings.md#lang) setting to one of the 21 embedded `.lang` files, or reads `/web/lang/<lang>.lang` from LittleFS when `webSpiffs` is on. On a 2 s timeout or an error it falls back to `en.lang`. `parseLang()` skips rewriting the DOM when the loaded file's own `lang` key is `en`, since the HTML is already English, then sets `<html lang>` and calls the page's own `load()`. Values pass through `esc()` and `convertLineBreaks()`. The settings page looks up `setting_<key>` keys for its descriptions; a key missing from a `.lang` file leaves that setting undescribed — see [#72](https://github.com/darthjee/esp8266_deauther/issues/72). Browser-language detection exists in `site.js` but is commented out, so the browser's own language is ignored.

**Endpoint table.** Every `server.on(...)` registration in `wifi::startAP()`, plus the `onNotFound` handler:

| Endpoint | Method | Purpose |
|---|---|---|
| `/`, `/index.html` | GET | the [disclaimer](web-interface/disclaimer.md) page |
| `/scan.html`, `/ssids.html`, `/attack.html`, `/settings.html`, `/info.html` | GET | the pages |
| `/style.css`, `/js/*.js` | GET | the shared stylesheet and scripts |
| `/lang/<code>.lang` | GET | one translation file per language |
| `/lang/default.lang` | GET | the file for the current [`lang`](../../../settings.md#lang) setting |
| `/run?cmd=<command>` | GET | runs a command line command; answers `OK` immediately |
| `/list?dir=<path>` | GET | lists a LittleFS directory as JSON |
| `/attack.json` | GET | the live attack status |
| anything else | GET | a file from LittleFS, else `index.html` (the captive portal, while on) or `404 FileNotFound` |

`scan.json`, `names.json`, `ssids.json` and `settings.json` are **not** endpoints: they are files written on demand by `save` and then served by the not-found file handler, from LittleFS.

## Related files and settings

`esp8266_deauther/wifi.{h,cpp}`, `esp8266_deauther/webfiles.h`, `esp8266_deauther/A_config.h` (the `AP_*`, `WEB_*` and `DEFAULT_LANG` defaults), `web_interface/`, and the settings that affect it: [`webInterface`](../../../settings.md#web-interface), [`webSpiffs`](../../../settings.md#web-spiffs), [`captivePortal`](../../../settings.md#captiveportal), [`lang`](../../../settings.md#lang), [`ssid`](../../../settings.md#ssid), [`password`](../../../settings.md#password), [`hidden`](../../../settings.md#hidden) and [`channel`](../../../settings.md#channel).

`web_interface/` also holds sample `scan.json`, `names.json`, `ssids.json`, `settings.json`, `attack.json` and an empty `run` file, so the folder can be opened directly in a browser without a device. `utils/web_converter/webConverter.py` generates `data/web/` and `webfiles.h` from it; that workflow is described in [Web converter](development-tools/web-converter.md).

## Limitations

- `/run` runs any command line command with no authentication, so anyone who can join the access point has full control of the device, `reset` and `reboot` included. `/list` exposes the LittleFS directory listing the same way. The captive portal answers every DNS query with the device's own address while it is on.
- The access point ships with a fixed default SSID and password, which are public knowledge.
- Embedding the web files in PROGMEM costs flash; the comment at the top of `webfiles.h` points at turning `USE_PROGMEM_WEB_FILES` off to save program memory, at the price of uploading the files to the file system by hand.
- Pages poll; nothing is pushed. The attack page refreshes its packet rates only on reload or after a start/stop, and the scan page re-enables its buttons on a fixed timer rather than on the scan actually finishing.
- Nothing is served while a scan runs.
- `info.html` is not in the nav bar; it is reachable only from the footer's **Credits** link.
- Known bugs, documented here as they are today and not fixed by this page:
  - [#72](https://github.com/darthjee/esp8266_deauther/issues/72): several of the 21 translation files are broken.
  - [#43](https://github.com/darthjee/esp8266_deauther/issues/43): several target list bugs reachable from the web interface, including a station with no listed access point failing to add.
