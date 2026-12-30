# Random

Opening the clock, the cached text, the timekeeping and the exit from the screen work as described in [Clock](../clock.md). This is the clock that the device shows by itself after the intro.

## What it does

Shows the time as groups of squares, drawn with the `Random_Plain_24` font. A square is either filled or empty. In each group, the number of filled squares is the digit, wherever they sit in the group, and the places are drawn again at random each time the screen refreshes (about every 3 seconds), so the picture keeps changing while the time stays the same.

### How to read it

The text has the layout `H HHH/MM MMM`, one group per digit; the space and the `/` are drawn by the font as blank gaps between the groups:

| Group | Digit | Columns | Squares | Possible digits |
|-------|-------|---------|---------|-----------------|
| First | Hour tens | 1 | 3 | 0 to 2 |
| Second | Hour units | 3 | 9 | 0 to 9 |
| After the `/` | Minute tens | 2 | 6 | 0 to 5 |
| Last | Minute units | 3 | 9 | 0 to 9 |

Each column has 3 squares, one above the other. Count the filled squares of a group to get its digit. An empty group is 0, and a group with every square filled is its largest value (3 for the hour tens, 9 for the hour units, 6 for the minute tens and 9 for the minute units).

The time 12:34 can be drawn like this (`#` is a filled square and `.` an empty one):

```text
 H   HHH     MM   MMM
 #   ..#     #.   ##.
 .   #..  /  #.   #..
 .   ...     #.   .#.
 1    2       3     4
```

Another drawing of the same time, a few seconds later, could place the same number of filled squares in other positions.

## How to use it

### Display

`CLOCK` menu, `RANDOM CLOCK`. Press A or B to go back to the menu. The same screen is shown by itself once the intro ends and no scan is running.

## How it works

- `Clock::randomClockString()` builds the text from the hour and the minute: `numberToBitsString()` splits each number into tens and units, and `digitToBitsString(digit, columns)` draws one group.
- A group has `columns * 3` squares. To place `digit` filled squares, it fills a random empty square until the count is reached. For digits above half of the squares it starts with all squares filled and empties `squares - digit` of them instead, so the result is the same: exactly `digit` filled squares.
- Each column is turned into a number from 0 to 7: the top square is worth 1, the middle one 2 and the bottom one 4, added up for the filled squares. The number is appended to the text as a decimal digit, which is why the font only defines the glyphs for the characters `0` to `7`: each one draws a column of three squares (`0` is three empty squares, `7` is three filled ones). The space between the tens and the units and the `/` between the hour and the minutes are blank glyphs of the same font.
- For the example above, the text sent to the display is `1 201/70 350`: `1` is one filled square at the top; `2`, `0`, `1` are one filled square in the middle of the first column and one at the top of the third; `7`, `0` are three filled squares in the first column of the minute tens; `3`, `5`, `0` are two filled squares at the top and middle of the first column and two at the top and bottom of the second.

## Related files and settings

- `esp8266_deauther/Clock.cpp`: `randomClockString()`, `numberToBitsString()`, `digitToBitsString()`, `columnsToString()` and `columnToString()`.
- `esp8266_deauther/src/esp8266-oled-ssd1306-4.1.0/OLEDDisplayFonts.h`: the `Random_Plain_24` font.
- `utils/font_helper/fonts/random/`: the font's images, with `generate.rb` that draws the filled and empty squares (see [Font helper](../font-helper.md)).
- `esp8266_deauther/DisplayUI.cpp`: the `RANDOM CLOCK` menu entry and the switch to this screen after the intro.

## Limitations

- At 00:00:00 the arrangement is drawn again on every refresh, so it flickers for that second ([#63](https://github.com/darthjee/esp8266_deauther/issues/63)).
