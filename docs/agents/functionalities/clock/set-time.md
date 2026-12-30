# Set time

Opening the clock, the timekeeping and the DS3231 module work as described in [Clock](../clock.md).

## What it does

Shows the time like the [regular clock](regular.md) (`HH:MM`, `ArialMT_Plain_24`) and lets the buttons change it. It is the only clock screen that edits the time, which is needed on boards without a DS3231 clock module, where the time is random after every restart.

## How to use it

### Display

`CLOCK` menu, `SET CLOCK`. Then:

| Button | Action |
|--------|--------|
| UP | Adds 1 minute. Holding it adds 10 minutes, repeating about every 250 ms while held. |
| DOWN | Subtracts 1 minute. Holding it subtracts 10 minutes, repeating about every 250 ms while held. |
| A or B | Leaves the screen and goes back to the menu. |

Example: from 07:58, UP shows 07:59 and then 08:00; from 23:59, UP shows 00:00, and from 00:00, DOWN shows 23:59.

## How it works

- Each press calls `DisplayUI::setTime(hour, minute +/- n, second)`. The seconds are never changed, and there is no direct control of the hour: it moves when the minutes carry.
- `setTime` wraps the values: 60 minutes carry to the next hour and the hour wraps from 23:59 to 00:00, in both directions.
- With a DS3231 module, `setTime` also writes the hour, minute and second to the module, so the new time is kept across restarts. Without one, the new time lives only in memory until the next restart.
- While the display is off after its timeout, the buttons are ignored, like on every other screen.

## Related files and settings

- `esp8266_deauther/DisplayUI.cpp`: the `SET CLOCK` menu entry (`DISPLAY_MODE::CLOCK` with `CLOCK_MODE::SET`), the UP and DOWN handlers and `setTime()`.

## Limitations

- Only whole minutes can be changed. To change the hour, press until the minutes carry.
- The hold steps of 10 minutes lose the part that overflows the minute count: at minute 55, holding UP gives minute 00 of the next hour instead of minute 05, and at minute 05, holding DOWN gives minute 59 of the previous hour instead of minute 55 ([#61](https://github.com/darthjee/esp8266_deauther/issues/61)).
