# Display and buttons

Part of the [Functionalities](../functionalities.md) index.

## What it does

The display shows menus, a loading screen for scans, the [packet monitor](packet-monitor.md), the [clock](clock.md) screens, an intro screen and a button test, all driven by up to four buttons: UP, DOWN, A and B. The menus let you start scans, view and select targets, launch attacks, open the clock screens, and toggle the highlight LED on boards that have one.

## How to use it

### Display

#### Navigation

In a menu, UP and DOWN move the cursor and wrap at both ends. A runs the selected entry. A long press of A (800 ms) runs its hold action when the entry has one; for example, long-pressing an access point in the list opens its detail menu instead of toggling its selection. B goes back to the parent menu.

Every menu below the main one starts with a `[BACK]` entry, with the cursor on the entry after it so the first press of A does not immediately go back. Long entries scroll horizontally.

The access point, station and name list menus do not open while their list is empty. The SSID list always opens (it has CLONE APs and RANDOM MODE above its entries).

#### Menu tree

```text
SCAN
  SCAN AP + ST
  SCAN AP
  SCAN ST
SHOW
  Accesspoints <count>     (each entry: tap to toggle selection, long-press to open detail)
    <access point detail>  (SSID, encryption, RSSI, channel, MAC, vendor, SELECT/DESELECT, CLONE, REMOVE)
    SELECT ALL
    DESELECT ALL
    REMOVE ALL
  Stations <count>         (each entry: tap to toggle selection, long-press to open detail)
    <station detail>       (name or MAC+vendor, MAC, vendor, AP, packets, channel, seen, SELECT/DESELECT, REMOVE)
    SELECT ALL
    DESELECT ALL
    REMOVE ALL
  Names <count>            (each entry: tap to toggle selection, long-press to open detail)
    <name detail>          (name, MAC, vendor, AP BSSID, channel, SELECT/DESELECT, REMOVE)
    SELECT ALL
    DESELECT ALL
    REMOVE ALL
  SSIDs <count>
    CLONE APs
    *RANDOM MODE
    <each SSID>            (tap to open detail, long-press to remove)
      <SSID detail>        (name, encryption toggle, REMOVE)
    REMOVE ALL
ATTACK
  *DEAUTH <count or rate>
  *BEACON <count or rate>
  *PROBE <count or rate>
  START / STOP
PACKET MONITOR             -> see packet-monitor.md
CLOCK                      -> see clock.md
  PREDATOR CLOCK
  CRYPTIC CLOCK
  RANDOM CLOCK
  CLOCK DISPLAY (regular)
  SET CLOCK
LED                        (only on boards defining HIGHLIGHT_LED; toggles the highlight LED)
```

For what happens inside SCAN, SHOW, ATTACK and PACKET MONITOR, see [scanning](scanning.md), [target lists](target-lists.md), [SSID list](ssid-list.md), [attacks](attacks.md) and [packet monitor](packet-monitor.md). For the CLOCK entries and their screens, see [clock](clock.md).

#### Buttons per screen

| Screen | UP | DOWN | A | B |
|--------|-----|------|---|---|
| Menu | Move cursor up (wraps) | Move cursor down (wraps) | Run entry (long-press: hold action) | Go back |
| Scan loading | (nothing) | (nothing) | Stop scan, return to menu | Stop scan, return to menu |
| Packet monitor | Channel up | Channel down | Stop, return to menu | Stop, return to menu |
| Clock set time | +1 min (hold: +10 min) | -1 min (hold: -10 min) | Return to menu | Return to menu |
| Clock display screens | (nothing) | (nothing) | Return to menu | (nothing) |
| Intro | (nothing) | (nothing) | (nothing) | (nothing) |
| Button test | (nothing) | (nothing) | Return to menu | Return to menu |

Holding UP or DOWN in the menu repeats the cursor movement. Holding UP or DOWN in the packet monitor repeats the channel change. When the display is off after a timeout, the first button press only wakes the display and does not act on the screen.

#### Intro

The intro is the first screen when the display is enabled. It shows the firmware name, author, version and a custom text line. After 2.5 seconds, once no scan is running, it switches to the [random clock](clock/random.md) display. If a scan is still running at that point it shows an animated "Scanning..." message until the scan finishes, then switches to the random clock. No button does anything on the intro screen.

#### Button test

Shows the state of UP, DOWN, A and B (pressed or not). It is only reachable with `screen mode buttontest`. A click of A or B returns to the menu (`screen mode menu` also does). The click fires on release, so the screen shows the button while it is held; holding A for 800 ms or more does not leave.

### Serial command line

```text
screen on                          # turn the display on
screen off                         # turn the display off
screen mode menu                   # switch to the menu
screen mode packetmonitor          # switch to the packet monitor view
screen mode buttontest             # switch to the button test
screen mode loading                # switch to the scan loading view
```

See [serialcommands.md](../../../serialcommands.md) for the full `screen` reference.

### Web interface

There is no display page in the web interface. The `displayInterface` and `displayTimeout` settings are available through the settings page; see [settings.md](../../../settings.md).

## How it works

`DisplayUI` owns the display, the buttons and every screen. It has a mode (`DISPLAY_MODE`) that decides what to draw and how the buttons behave.

### Modes

`DISPLAY_MODE` values: `MENU`, `LOADSCAN`, `PACKETMONITOR`, `INTRO`, `CLOCK` (set time), `CLOCK_DISPLAY` (regular, cryptic, predator and random screens), `BUTTON_TEST`, `RESETTING` and `OFF`.

`DisplayUI::draw()` runs about 10 times per second (`drawInterval`, 100 ms) and dispatches to a draw function per mode: `drawMenu()`, `drawLoadingScan()`, `drawPacketMonitor()`, `drawIntro()`, `drawClock()`, `drawButtonTest()` or `drawResetting()`.

### Menus

Menus are built by `createMenu()` and `addMenuNode()`. Each `Menu` has a list of `MenuNode` entries, a pointer to its parent menu, a selected-entry index and a build function. `changeMenu()` clears the current menu, runs the build function (which re-adds the entries) and, when the menu has a parent, inserts a `[BACK]` entry at position 0 and sets the cursor to position 1. `goBack()` changes to the parent menu.

Each `MenuNode` has a `getStr` function for the displayed text, a `click` function for A and an optional `hold` function for long-pressing A (800 ms). Menu entries that open a submenu use `click` to call `changeMenu()`. Entries that act on a single item (toggling selection, removing) use `click` for the primary action and `hold` for the detail view.

### Display timeout

`DisplayUI::update()` checks the timeout after drawing. The setting `displayTimeout` (default 600 seconds, defined as `DISPLAY_TIMEOUT` in `A_config.h`) is read from the settings store. When `currentTime` exceeds the timeout value and `buttonTime` is older than `currentTime - timeout`, the display is turned off. When the display is off and a button is pressed, `buttonTime` is updated, which causes the next `update()` call to turn the display back on. Because the check requires `currentTime > timeout`, the timeout cannot trigger in the first `displayTimeout` seconds after boot.

### DEBUG_DISPLAY

A compile-time define in `DisplayUI.h`, added by this fork in [#20](https://github.com/darthjee/esp8266_deauther/issues/20). When defined (it is, by default), `DisplayUI::showDebugMessage(String)` draws a message on the first display row. Nothing calls it today; it is an available helper to use from code while debugging, not a visible feature.

## Related files and settings

- `esp8266_deauther/DisplayUI.{h,cpp}`: the display, menus, buttons, all draw functions and the timeout.
- `esp8266_deauther/A_config.h`: button pins (`BUTTON_UP`, `BUTTON_DOWN`, `BUTTON_A`, `BUTTON_B`), `DISPLAY_TIMEOUT`, `HIGHLIGHT_LED` and display controller selection.
- `esp8266_deauther/CLI.cpp`: the `screen` command (`screen on`, `screen off`, `screen mode`).
- [settings.md](../../../settings.md): `displayInterface` (enables the display at boot) and `displayTimeout` (turns the display off after that many seconds without a button press).
- [serialcommands.md](../../../serialcommands.md): the `screen` command reference.
- [Board support](board-support.md): pin wiring, display controller setup and which boards define which buttons and LED.

## Limitations

- `BUTTON_B` defaults to 255 in `A_config.h`, which the button library treats as not wired and never sets up. Only two board definitions set it (the DSTIKE USB and one Maltronics board). On every other board B is unavailable, and the `[BACK]` entry is the only way to go back.
- The `LED` entry in the main menu exists only on boards that define `HIGHLIGHT_LED`. Three board definitions set it.
- The button test is reachable only through `screen mode buttontest`. A or B leaves it (only A on boards without a B button).
- Behavior was checked by reading the code, not tested on a device.

### Known mismatches

Fixing these is tracked in separate issues:

- [#68](https://github.com/darthjee/esp8266_deauther/issues/68): `settings.md` says `displayTimeout` 0 disables the timeout. In `DisplayUI::update()` a value of 0 makes the display turn off right away and wake only through `screen on`.
- [#62](https://github.com/darthjee/esp8266_deauther/issues/62): B does not leave the clock display screens.
- [#162](https://github.com/darthjee/esp8266_deauther/issues/162): removing the last access point, station or name keeps its detail menu open, and crashes for a station.
- [#163](https://github.com/darthjee/esp8266_deauther/issues/163): holding A to remove an SSID moves the cursor up.
- [#164](https://github.com/darthjee/esp8266_deauther/issues/164): `screen off` is undone after a recent button press.
- [#165](https://github.com/darthjee/esp8266_deauther/issues/165): the button test screen swaps the A and B labels.
