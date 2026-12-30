# Cryptic

Opening the clock, the cached text, the timekeeping and the exit from the screen work as described in [Clock](../clock.md).

## What it does

Shows the time as `HH:MM`, like the [regular clock](regular.md), but every digit is drawn as a symbol of the `Cryptic_Plain_36` font, so the time can only be read by someone who knows the symbols. The text sent to the display is the same as in the regular clock (for example `12:34`); only the glyphs differ. The font is 36 pixels tall and its glyphs are between 17 and 25 pixels wide. The `:` is a plain vertical bar.

The digits `0` to `4`:

```text
      0                1                2                3                4

         ##       ##    ##             #                             ###########
         ##       ##    ##             ##               #            ###########
        ###       ##   ###            ###               ##               ##
        ##        ##   ##             ####             ###               ##
       ##         ##  ###            ## ##             ####              ##
       ##         ##  ##             ##  ##           #####              ##
      ##          ## ###            ##   ##           ## ##              ###
      ##          ## ##             ##    ##          ## ###            #####
     ##           #####            ##     ##         ###  ##           ######
     ##           ####                 ##            ##   ##           ######
    ##            ####                ###            ##   ###          #######
    ##            ###                 ####          ###    ##         ##### ##
   ##             ##                 #####          ##     ##         ## ## ##
   ##             ##                 ## ###         ##     ###        ## ## ###
  ##              ##                ###  ##        ###########       ### ##  ##
  ##              ##                ##   ###       ###########       ##  ##  ##
 ##               ##               ###    ##                         ##  ##  ###
                  ##               ##     ##                         ##  ##   ##
```

The digits `5` to `9`:

```text
     5               6               7               8               9

    ##               #          ##########      ###########
    ##               ##         ##########       ##########      #########
    ##              ###         ###     ##       ##  ## ##       ##    ###
##########          ###          ###   ##         ## ## ##        ##  ###
##########          ####          ### ##          ## ####          #####
    ##             #####           ####            ######           ###
    ##             #####            ##             #####         #########
    ##             ######           ##              ####         #########
    ##            #######           ##              ###          ###   ##
    ##            ## ####           ##               ##           ### ##
   ###            ## ## ##          ##               ##            ####
   ###           ### ## ##          ##               ##             ##
  ####           ##  ## ##      ##########           ##          #########
  ####           ##  ##  ##     ##########           ##          ##    ###
 ## ##          ###  ##  ##         ##               ##           ##  ###
 ## ##          ##   ##  ##         ##               ##            #####
### ##          ###########         ##           ##########         ###
##  ##          ###########                      ##########
```

The time 12:34 is shown as:

```text
 ##    ##       #                               ###########
 ##    ##       ##                     #        ###########
 ##   ###      ###         ##          ##           ##
 ##   ##       ####        ##         ###           ##
 ##  ###      ## ##        ##         ####          ##
 ##  ##       ##  ##       ##        #####          ##
 ## ###      ##   ##       ##        ## ##          ###
 ## ##       ##    ##      ##        ## ###        #####
 #####      ##     ##      ##       ###  ##       ######
 ####           ##         ##       ##   ##       ######
 ####          ###         ##       ##   ###      #######
 ###           ####        ##      ###    ##     ##### ##
 ##           #####        ##      ##     ##     ## ## ##
 ##           ## ###       ##      ##     ###    ## ## ###
 ##          ###  ##       ##     ###########   ### ##  ##
 ##          ##   ###      ##     ###########   ##  ##  ##
 ##         ###    ##                           ##  ##  ###
 ##         ##     ##                           ##  ##   ##
```

Each figure was generated from the font's `.pbm` images in `utils/font_helper/fonts/crypt_36/`: every 2x2 block of pixels becomes one character, `#` if any pixel of the block is lit and a space otherwise, so the figures are half the size of the real glyphs in each direction.

## How to use it

### Display

`CLOCK` menu, `CRYPTIC CLOCK`. Press A or B to go back to the menu.

## Related files and settings

- `esp8266_deauther/Clock.cpp`: `Clock::setMode()` selects `Cryptic_Plain_36` for `CLOCK_MODE::CRYPTIC`.
- `esp8266_deauther/src/esp8266-oled-ssd1306-4.1.0/OLEDDisplayFonts.h`: the `Cryptic_Plain_36` font.
- `utils/font_helper/fonts/crypt_36/`: the font's source images and script (see [Font helper](../font-helper.md)).
- `esp8266_deauther/DisplayUI.cpp`: the `CRYPTIC CLOCK` menu entry.
