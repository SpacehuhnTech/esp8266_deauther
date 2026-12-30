# Settings and persistence

Part of the [Functionalities](../functionalities.md) index.

## What it does

Keeps the device's settings and data across restarts, and provides the paths that reset or wipe them. This page owns the storage mechanism and the reset paths. The individual settings are documented in the root [settings.md](../../../settings.md), and the browser form is documented in [web-interface/settings.md](web-interface/settings.md) — both already defer "how they are stored" to this page.

## How to use it

### Serial command line

`get <setting>`, `set <setting> <value>`, `save settings`, `load settings` and `reset`, plus `format` and `sysinfo` for the filesystem side. See [serialcommands.md](../../../serialcommands.md#get), [`set`](../../../serialcommands.md#set), [`load`/`save`](../../../serialcommands.md#load-save), [`reset`](../../../serialcommands.md#reset), [`format`](../../../serialcommands.md#format) and [`sysinfo`](../../../serialcommands.md#sysinfo) for the exact syntax; it is not repeated here.

### Web interface

See [web-interface/settings.md](web-interface/settings.md), which covers the settings form and its buttons.

### Display

There is no settings screen. The only display involvement is the `Resetting...` screen shown while the reset button is held (see [Resetting and wiping](#resetting-and-wiping) below).

## How it works

### Where the data lives

- **EEPROM is the only copy the firmware reads back.** `EEPROMHelper` (a thin wrapper over the Arduino `EEPROM` library) stores the whole `settings_t` struct as one binary blob at `SETTINGS_ADDR` (100), inside an EEPROM of `EEPROM_SIZE` (4095) bytes. `BOOT_COUNTER_ADDR` (1) holds the boot counter described below.
- **`/settings.json` is written on every save and never read by the firmware** — it is the web interface's view of the last save: the web interface fetches it directly to build its form. A setting changed over serial but not yet saved does not show up in the browser until the next save.
- The `settings_t` struct layout *is* the storage format. `MAGIC_NUM` (3416245) only proves something was written by this firmware, not that the field layout matches — see [Limitations](#limitations).

### The settings lifecycle

- `settings::load()`, called from `setup()`: reads the blob, and if `magic_num` matches, adopts it, overwrites the three version fields with the compiled-in version, and saves again; if it does not match, calls `reset()` and saves. Either way it repairs an invalid station or AP MAC with a random one.
- Changing a setting goes through the `set*` setters, each of which marks the in-memory copy as changed. A change takes effect immediately; it is not persisted until a save.
- `settings::save(force)` writes to EEPROM only when `force` is passed or a setting changed since the last save, then writes `/settings.json` and clears the changed flag.
- `settings::print()` dumps the same data to the serial console in a flattened, human-readable form; it runs on `get settings`.

### Autosave

`loop()` calls `names.save(false)`, `ssids.save(false)` and `settings::save(false)` once `autosave.enabled` is set and the autosave interval has elapsed since the last autosave; `CLI.cpp` duplicates the same check for the script/queue path. Because each `save(false)` call is a no-op unless that object actually changed, an idle device does not rewrite flash. `AUTOSAVE_ENABLED` and `AUTOSAVE_TIME` (30000) in `A_config.h` are the compiled-in defaults. The interval is compared directly against a `millis()` delta, so it is in milliseconds. These defaults are not applied yet — see [Limitations](#limitations).

### Resetting and wiping

| Path | Clears |
|---|---|
| Reset button held 5 s | Settings only — `settings::reset()` then `settings::save(true)`. Shows `Resetting...` on the display, sets the LED to scan mode, blocks for 2 s, then restores the previous screen. |
| [`reset`](../../../serialcommands.md#reset) serial command | Settings in RAM only — it does **not** save, so a reboot undoes it. This is why the web interface sends `reset;;save settings`. |
| `RESET_SETTINGS` build flag | Settings — `settings::reset()` followed by `settings::save()` instead of `settings::load()` at setup. |
| `FORMAT_SPIFFS` / `FORMAT_EEPROM` build flags | LittleFS / the whole EEPROM, at every boot while defined. |
| Boot counter | LittleFS **and** the whole EEPROM, after 3 boots that never reached `loop()`. |
| [`Reset_Sketch/`](../../../Reset_Sketch/README.md) | EEPROM, LittleFS, and the stored WiFi credentials (`ESP.eraseConfig()`), then reboots. Also replaces the firmware. Its `README.md` gives three ways to apply it: the sketch itself, the `reset_*.bin` images, and `blank_1MB.bin`. |

### The boot counter

`EEPROMHelper::checkBootNum()` reads a `{magic_num, boot_num}` struct from `BOOT_COUNTER_ADDR` and returns true only when the magic number matches *and* `boot_num < 3`, incrementing it as it goes. When it returns false, `setup()` formats LittleFS and the EEPROM and resets the counter to 1. The counter is reset back to 1 on the first pass through `loop()`, so only a crash before that point counts towards the limit.

### Persisted files

| File | Owner |
|---|---|
| `/settings.json` | This page, plus the root [settings.md](../../../settings.md) for the values. |
| `/names.json` | [Target lists](target-lists.md) |
| `/ssids.json` | [SSID list](ssid-list.md) |
| `/scan.json` | [Scanning](scanning.md) |
| `/autostart.txt` | [Serial command line](command-line.md) |

## Related files and settings

- `esp8266_deauther/settings.{h,cpp}`: the settings struct, the lifecycle (`load`/`save`/`reset`/`print`) and the getters/setters.
- `esp8266_deauther/EEPROMHelper.h`: the EEPROM wrapper and the boot counter.
- `esp8266_deauther/A_config.h`: `SETTINGS_ADDR`, `EEPROM_SIZE`, `BOOT_COUNTER_ADDR`, the autosave defaults, and the `FORMAT_SPIFFS`/`FORMAT_EEPROM`/`RESET_SETTINGS` build flags.
- `esp8266_deauther/esp8266_deauther.ino`: `setup()` (boot counter, format flags, loading settings) and `loop()` (autosave, the reset button).
- `esp8266_deauther/CLI.cpp`: the `get`/`set`/`reset`/`load`/`save` branches, and the duplicated autosave check.
- `Reset_Sketch/`: the standalone sketch (and its prebuilt images) that wipes everything and reflashes the firmware.
- `web_interface/js/settings.js`: fetches `/settings.json` to build the settings form.
- [settings.md](../../../settings.md): what each individual setting means.
- [web-interface/settings.md](web-interface/settings.md): the browser form.
- [serialcommands.md](../../../serialcommands.md): the `get`, `set`, `load`/`save`, `reset`, `format` and `sysinfo` commands.

## Limitations

- **The AP password is stored and served in cleartext**: in the EEPROM blob, in `/settings.json` (which the web interface serves to any client connected to the access point), and in the output of `get settings` and `get password`.
- **A struct change silently invalidates saved settings.** `MAGIC_NUM` does not encode the layout and is not bumped per version, so firmware whose `settings_t` differs reads an old blob as valid and interprets the bytes at the new offsets.
- **Not every board has a reset button.** `RESET_BUTTON` falls back to pin 0 only when no other button already uses pin 0; otherwise it falls back to 255, and the button library treats 255 as "no pin" — `enable()` skips `pinMode` and `read()`/`update()` stay guarded, so the button is inert rather than broken. `MALTRONICS` sets it to pin 5.
- `EEPROM_SIZE` is 4095 while `Reset_Sketch/` clears 4096 bytes — harmless, but the two numbers look like they should match.
- Behavior was checked by reading the code, not tested on a device.

### Known bugs

Fixing these is tracked in separate issues. The page documents current behavior, not the intended behavior:

- [#82](https://github.com/darthjee/esp8266_deauther/issues/82): `settings::reset()` never assigns `data.autosave`, so the `AUTOSAVE_ENABLED`/`AUTOSAVE_TIME` defaults in `A_config.h` reach no code path and a reset can leave autosave disabled with whatever value happened to be in memory.
- [#84](https://github.com/darthjee/esp8266_deauther/issues/84): `load settings <file>`/`save settings <file>` is documented in [serialcommands.md](../../../serialcommands.md#load-save), but that branch is commented out in `CLI.cpp`, so it fails with a parameter error.
- [#142](https://github.com/darthjee/esp8266_deauther/issues/142): a quote or backslash in the access point SSID or password produces invalid `/settings.json`.
- [#143](https://github.com/darthjee/esp8266_deauther/issues/143): `get settings` alters an SSID or password containing commas, braces or quotes, because `settings::print()` removes or replaces those characters in the values too.
