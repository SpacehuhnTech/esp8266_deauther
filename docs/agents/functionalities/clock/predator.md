# Predator

Opening the clock, the cached text, the timekeeping and the exit from the screen work as described in [Clock](../clock.md).

## What it does

Shows the time as `HH:MM`, like the [regular clock](regular.md), but every digit is drawn as a symbol of the `Predator_Plain_24` font, so the time can only be read by someone who knows the symbols. The text sent to the display is the same as in the regular clock (for example `12:34`); only the glyphs differ. The font is 24 pixels tall and each digit is 32 pixels wide. The `:` has no drawing: it is a 6-pixel blank gap between the hour and the minutes.

The digits `0` to `4`:

```text
       0                   1                   2                   3                   4

       ##                  ##                  ##
       ##                  ##                  ##
 ##### ## #####      ##### ## #####      ##### ## #####               #####               #####
 ##### ## #####      ##### ## #####      ##### ## #####               #####               #####
    ##   ##             ##                  ##   ##                                 ##   ##
   ###   ###           ###                 ###   ###                               ###   ###
  ###     ###          ##                 ###     ###                             ###     ###
  ##       ##                             ##       ##                             ##       ##
  ###     ###                             ###                 ###                 ###
  ####   ###                              ####                ####                ####
   ###   ##                                ###                 ###                 ###
    ##                                      ##                  ##                  ##
```

The digits `5` to `9`:

```text
       5                   6                   7                   8                   9

       ##                                      ##                  ##                  ##
       ##                                      ##                  ##                  ##
 ##### ##                                ##### ##            ##### ## #####            ##
 ##### ##                                ##### ##            ##### ## #####            ##
    ##                  ##   ##             ##                                      ##   ##
   ###                 ###   ###           ###                                     ###   ###
  ###                 ###     ###         ###                                     ###     ###
  ##                  ##       ##         ##                                      ##       ##
  ###     ##          ###     ###                 ##          ###     ##          ###      ###
  ####   ###          ####   ###                 ###          ####   ###          ####    ####
   ###   ##            ###   ##                  ##            ###   ##            ###    ###
    ##                  ##                                      ##                  ##    ##
```

The time 12:34 is shown as (the blank column in the middle is the `:`):

```text
       ##               ##
       ##               ##
 ##### ## #####   ##### ## #####                #####            #####
 ##### ## #####   ##### ## #####                #####            #####
    ##               ##   ##                               ##   ##
   ###              ###   ###                             ###   ###
   ##              ###     ###                           ###     ###
                   ##       ##                           ##       ##
                   ###                  ###              ###
                   ####                 ####             ####
                    ###                  ###              ###
                     ##                   ##               ##
```

Each figure was generated from the font's `.pbm` images in `utils/font_helper/fonts/predator/`: every 2x2 block of pixels becomes one character, `#` if any pixel of the block is lit and a space otherwise, so the figures are half the size of the real glyphs in each direction.

## How to use it

### Display

`CLOCK` menu, `PREDATOR CLOCK`. Press A or B to go back to the menu.

## Related files and settings

- `esp8266_deauther/Clock.cpp`: `Clock::setMode()` selects `Predator_Plain_24` for `CLOCK_MODE::PREDATOR`.
- `esp8266_deauther/src/esp8266-oled-ssd1306-4.1.0/OLEDDisplayFonts.h`: the `Predator_Plain_24` font.
- `utils/font_helper/fonts/predator/`: the font's source images and script (see [Font helper](../font-helper.md)).
- `esp8266_deauther/DisplayUI.cpp`: the `PREDATOR CLOCK` menu entry.

## Limitations

- Four digits and the `:` add up to 134 pixels, 6 more than the 128-pixel width of the display. The text is centered, so about 3 pixels are cut at each end; those columns are empty in every glyph, so nothing visible is lost.
