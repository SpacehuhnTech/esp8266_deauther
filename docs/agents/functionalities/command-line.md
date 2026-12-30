# Serial command line

Part of the [Functionalities](../functionalities.md) index.

## What it does

The command line (`CLI`) reads text commands, parses them and runs them. Commands come from three places: lines typed over serial, lines of a script file such as `/autostart.txt`, and the web interface, which sends them through `GET /run?cmd=<command>`. All three end up in the same parser, so a command behaves the same whichever way it arrives.

This document covers the machinery that reads and dispatches commands. The commands themselves are in [serialcommands.md](../../../serialcommands.md).

## How to use it

### Display

The display has no command input. It can only start the same features through its menus; see [display.md](display.md).

### Serial command line

Connect a serial terminal to the board at 115200 baud and end each line with a newline (`\n`). A carriage return is also accepted and ignored. Each line is run as soon as it arrives.

```text
help                        # list the commands
scan -t 5s                  # run a scan for 5 seconds
scan -t 5s;;show aps        # two commands on one line, separated by ;;
set serialEcho false        # stop echoing commands back
```

- `;;` separates several commands on one line. `\;;` is a literal `;;` and does not split.
- A space separates arguments. Wrap an argument in double quotes to keep spaces in it (`add ssid "my network"`), and put a backslash before a character to take it literally (`\"`, `\ `).
- A line whose first word is `//` is a comment: it is printed and not run.
- `delay <time>` pauses the command line for the given time, for example `delay 500` (milliseconds) or `delay 2s`.
- `run <file>` loads a script file and queues its lines. `stop script` (or `stop`, which stops everything) empties the queue.

### Web interface

The web interface runs commands by requesting `/run?cmd=<command>`, for example `/run?cmd=stop%20attack`. The device answers `OK` straight away (the endpoint exists only while the web interface is on) and then runs the command. The command's output goes to the serial port, not back to the browser. See [serialcommands.md](../../../serialcommands.md) for the commands the pages use.

## How it works

- `CLI::update()` is called on every pass of `loop()`. When a byte is waiting on serial it reads one line with `Serial.readStringUntil('\n')` and passes it to `exec()`. Otherwise, when the queue holds a line, no delay is active, no scan is running (`Scan::isScanning()`) and no attack is running (`Attack::isRunning()`), it takes the oldest queued line and passes it to `exec()`. Only one line runs per pass.
- `exec()` skips empty input and hands the line to `runLine()`. `runLine()` splits it at every `;;` that is not escaped with a backslash and calls `runCommand()` for each part.
- `runCommand()` removes line breaks, splits the text into arguments (spaces, double quotes and backslash escapes, as above) and reads at most the first 512 characters of each command. It prints comment lines. With `serialEcho` on it prints every other command first, prefixed with `# `. Then a long `if`/`else if` chain on the first word picks the command to run.
- The web `/run` handler in `wifi.cpp` sends the `OK` reply and then calls `cli.exec()` with the `cmd` argument, the same call the serial path uses.
- `execFile()` is used by `run <file>` and at boot. It reads the whole file, splits it into lines, puts them at the front of the queue and keeps the lines already queued after them. A script can therefore run another script, which is carried out right after the line that called it. A missing or empty file queues nothing.
- Queued lines are run one at a time by `update()`, so a script waits while a scan or attack is running. Lines typed over serial, and commands sent through `/run`, are not queued and run immediately, even during a scan or attack.
- The `delay` command does not use the queue. It keeps the program in a loop for the requested time, still updating the access point, scan, attack, random SSID mode, LED and autosave, but not the display or the command line. Serial input arriving meanwhile waits in the serial buffer.

### Autostart

`setup()` calls `cli.load()`. It makes sure `/autostart.txt` exists, creating it when it does not with these default lines:

```text
scan -t 5s
sysinfo
```

It then queues the file with `execFile()`. The lines run from `loop()` once the queue is allowed to run, so the device first runs a 5 second scan and prints its system information. Edit the file, for example with `write` or `replace`, to change what the device does at startup. `CLI::load(filepath)` can point the loader at another file. An empty file runs nothing.

### Settings

| Setting | Key for `get`/`set` | Default | Effect |
|---------|---------------------|---------|--------|
| `serialInterface` | `serial` | `true` | Read once at boot. When `false`, `setup()` prints a warning and closes the serial port (`Serial.end()`). |
| `serialEcho` | `serialEcho` | `true` | Prints each command, prefixed with `# `, before running it. Takes effect immediately. |

Both can be read and changed with `get` and `set`, and `/run?cmd=set serial false` works too.

## Related files and settings

- `esp8266_deauther/CLI.{h,cpp}` — the `CLI` class, the parser and every command.
- `esp8266_deauther/esp8266_deauther.ino` — opens the serial port at 115200 baud, calls `cli.load()` and `cli.enable()` in `setup()`, and `cli.update()` in `loop()`.
- `esp8266_deauther/wifi.cpp` — the `/run` handler.
- `esp8266_deauther/functions.h` — `readFile()`, `checkFile()` and the other file helpers `execFile()` uses.
- `esp8266_deauther/language.h` — the command words, the default autostart text and the CLI messages.
- [serialcommands.md](../../../serialcommands.md) — the command reference.
- [settings.md](../../../settings.md) — `serialInterface` and `serialEcho`.
- [scanning.md](scanning.md) and [attacks.md](attacks.md) — the features the queue waits for.

## Limitations

- Queued lines, which include everything from a script and from `/autostart.txt`, wait while a scan or attack is running.
- Each command is read up to 512 characters; anything after that is ignored.
- A `;;` inside a quoted argument still splits the line; only a backslash escapes it.
- The `/run` endpoint has no authentication. Anyone connected to the device's access point can run any command, including `set`, `reset` and `reboot`. The access point is the only protection.
- With `serialInterface` off, nothing can be typed or printed over serial, but `/autostart.txt` and `/run` still work.
- `delay` stops the display from updating and serial lines from being read until it ends.
- The `CLI::enable()` and `CLI::disable()` methods set the `enabled` flag and print a message, but nothing reads the flag and nothing calls `disable()`.
- Behavior was checked by reading the code, not tested on a device.
