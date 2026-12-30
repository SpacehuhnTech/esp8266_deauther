# Regular

Opening the clock, the cached text, the timekeeping and the exit from the screen work as described in [Clock](../clock.md).

## What it does

Shows the time as plain digits, `HH:MM`, in the 24-hour format, in the `ArialMT_Plain_24` font.

For example, at 07:05 in the morning and at 21:30 in the evening the display shows:

```text
07:05
21:30
```

The seconds are not shown. Because the text is only recomputed every few seconds, the minute can change up to about 3 seconds late.

## How to use it

### Display

`CLOCK` menu, `CLOCK DISPLAY`. Press A or B to go back to the menu.

## Related files and settings

- `esp8266_deauther/Clock.cpp`: `Clock::regularClockString()` and `formatTime()` build the text, padding each number to two digits.
- `esp8266_deauther/DisplayUI.cpp`: the `CLOCK DISPLAY` menu entry, which selects `CLOCK_MODE::REGULAR`.
