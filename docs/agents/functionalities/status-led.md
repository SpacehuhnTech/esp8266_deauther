# Status LED

Part of the [Functionalities](../functionalities.md) index.

## What it does

The status LED reports the device's current activity through colour — off, scanning, attacking, or idle — and during a sniffer scan it doubles as a deauth detector. It is separate from the highlight LED present on boards that have one.

## How to use it

### Display

Nothing for the status LED. The only LED entry in the main menu is the highlight-LED toggle, and only on boards that define `HIGHLIGHT_LED` — see [display.md](display.md).

### Serial command line

`led <r> <g> <b>`, `led <#rrggbb>` and `set ledEnabled <bool>`; see [serialcommands.md#led](../../../serialcommands.md#led) and [`ledEnabled`](../../../settings.md#ledenabled) for the exact syntax rather than repeating it here. Also see [`minDeauths`](../../../settings.md#mindeauths): that threshold decides how long scan colour lasts (see below).

### Web interface

No dedicated control. `ledEnabled` appears as a checkbox only because `web_interface/js/settings.js` renders every key of `/settings.json`; see [web-interface/settings.md](web-interface/settings.md).

## How it works

### Mode selection

`led::update()`, called once per `loop()` pass (`esp8266_deauther.ino`), picks one of four modes in a fixed priority order — only the first matching branch runs:

1. **off** — `settings::getLEDSettings().enabled` is false (the `ledEnabled` setting).
2. **scan** — while `scan.isScanning() && scan.deauths < min_deauth_frames`. This is what makes the LED a deauth detector: during a sniffer scan it stays in scan colour until enough deauth frames are seen, then falls through to attack or idle colour. The threshold is the struct field `min_deauth_frames` (`settings.h`, seeded from `MIN_DEAUTH_FRAMES`, default 3); the key the user sees in `get`/`set` and in `/settings.json` is [`minDeauths`](../../../settings.md#mindeauths), not `minDeauthFrames`. `web_interface/scan.html`'s "wait until the blue LED turns off (or changes to green)" instruction is really this fall-through from scan to attack or idle.
3. **attack** — while `attack.isRunning()`.
4. **idle** — otherwise.

`led::setMode()` repaints only when the mode actually changed, unless `force` is passed. `CLI.cpp`'s `stop` command forces idle; the 5-second reset-button hold in `esp8266_deauther.ino`'s `loop()` calls `setMode(SCAN)` before resetting settings and `setMode(IDLE)` once it is done.

### Colours, brightness and LED types

The per-mode colours come from `LED_MODE_OFF`/`SCAN`/`ATTACK`/`IDLE` in `A_config.h`, defaulting to black, blue, red and green; a board may override them. `led::setColor()` is one `#if/#elif` chain, one branch per LED type, so the order the branches appear in `led.cpp` is the precedence order if a board ever selected more than one. `LED_MODE_BRIGHTNESS` (default 10) means something different in each case:

| LED type | Brightness (`LED_MODE_BRIGHTNESS`) |
|---|---|
| `LED_DIGITAL` | Ignored entirely — each channel is simply on or off. |
| `LED_RGB` | A percentage: a non-zero channel becomes `value * LED_MODE_BRIGHTNESS / 100`, so the default 10 means 10%. |
| `LED_NEOPIXEL` | Passed once to `strip.setBrightness()`, a 0–255 scale, so the default 10 is roughly 4%. |
| `LED_DOTSTAR` | Same 0–255 `strip.setBrightness()` scale as `LED_NEOPIXEL`. |
| `LED_MY92` | Written straight into its own channel as a raw value. |

`A_config.h` selects a type: `LED_NEOPIXEL` is derived from `LED_NEOPIXEL_RGB`/`LED_NEOPIXEL_GRB`, which only differ in channel order; if no type is defined at all, it forces `LED_DIGITAL` with `USE_LED false`, otherwise `USE_LED true`. `settings::reset()` seeds `ledEnabled` from `USE_LED`, so a board with no LED starts with the feature off.

`LED_RGB` and the RGB NeoPixel channel order (`LED_NEOPIXEL_RGB`) are supported in code but selected by no board today — they appear only inside the commented reference block at the bottom of `A_config.h` (opening at line 622).

### Setting a colour by hand

`led <r> <g> <b>` and `led <#rrggbb>` call `led::setColor()` directly, bypassing the mode machine above. The next `led::update()` call in `loop()` overwrites it, so a colour only sticks while LED updates are off (`set ledEnabled false`) — which is also how to turn the LED off for good.

### The highlight LED

A single pin, `HIGHLIGHT_LED` (16), set by three board blocks in `A_config.h`: `DSTIKE_DEAUTHER_OLED_V6`/`DSTIKE_DEAUTHER_MOSTER_V5`, `DSTIKE_DEAUTHER_WATCH`/`DSTIKE_DEAUTHER_MINI`, and `DSTIKE_DEAUTHER_WATCH_V2`/`DSTIKE_DEAUTHER_MINI_EVO` — six board macros in total. It is entirely separate from `led::`: it ignores `ledEnabled` and every LED setting. `DisplayUI::setupLED()` runs on the first pass through `loop()` (not in `setup()`) and turns it on; the main menu then gets an extra "LED" entry that toggles it (see [display.md](display.md)). It is compiled out on boards that do not define the pin.

## Related files and settings

- `esp8266_deauther/led.{h,cpp}`: the mode machine and the per-type `setColor()`/`setup()`.
- `esp8266_deauther/A_config.h`: the `LED_*` type defines, `USE_LED`, and the per-mode colour and brightness macros.
- `esp8266_deauther/CLI.cpp`: the `led` command and the forced idle on `stop`.
- `esp8266_deauther/DisplayUI.cpp`: the highlight LED.
- `esp8266_deauther/esp8266_deauther.ino`: `led::update()` in `loop()` and the reset-button path.
- `web_interface/js/settings.js`: renders `ledEnabled` as a generic settings checkbox.
- [serialcommands.md#led](../../../serialcommands.md#led), [`ledEnabled`](../../../settings.md#ledenabled) and [`minDeauths`](../../../settings.md#mindeauths).
- [Settings and persistence](settings.md) and [Scanning](scanning.md) — the siblings referenced above.
- [Board support](board-support.md): per-board LED pins, types and colour overrides.

## Limitations

- **The digital LED polarity reads backwards.** `LED_ANODE` selects which level lights a channel, but no board block in `A_config.h` defines it, so it always falls back to its default `false`. With that default, `led::setColor()` writes `digitalWrite(pin, r == 0)`, so a channel that should be lit is driven LOW — the macro name suggests the opposite of what it does. This matches the real common-anode wiring of the digital boards, so it is not filed as a bug.
- **The `LED_RGB` branch writes all three pins unconditionally.** `led::setup()` and the `LED_DIGITAL` branch of `setColor()` both guard each pin with `pin < 255` ("this board has no such channel"); the `LED_RGB` branch does not, and calls `analogWrite()` on all three pins regardless. Not filed as a bug either: no board selects `LED_RGB`, so the path is unreachable as shipped.
- `LED_MODE_BRIGHTNESS` means a different thing per LED type (see the table above), and is ignored entirely for `LED_DIGITAL`.
- **MY92xx boards write the brightness channel in every mode.** `setColor()` always writes `LED_MODE_BRIGHTNESS` into `LED_MY92_CH_BRIGHTNESS` (channel 3), including in off mode and at boot. On an MY9291 that channel is presumably white, so a lamp may glow faintly instead of going dark. Found by reading the code, not tested on a device.
- No web or display control over the status LED itself — only the separate highlight LED has a menu toggle.
- Behavior was checked by reading the code, not tested on a device.

### Known bugs

Fixing these is tracked in separate issues. The page documents current behavior, not the intended behavior:

- [#144](https://github.com/darthjee/esp8266_deauther/issues/144): with `ledEnabled` false, a digital LED with `LED_ANODE` false is not written to after boot, so it can stay lit. Found by reading the code, not reproduced on a device.
