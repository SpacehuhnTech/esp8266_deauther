# Testing

Every component of the repository has automated checks. Their tests live in `tests/` (except the font helper's specs, which stay in `utils/font_helper/spec/`), each runs locally through a script in `.claude/scripts/`, and each runs on CI as a job of the CircleCI `test` workflow. The commands to run for a given change are listed in [CI Checks](contributing.md#ci-checks), and the owner of each test folder in [Folder Structure](folder-structure.md#tests).

The sections below cover the firmware, the web interface and the Python utilities. The font helper's RSpec and RuboCop checks are described with the [font helper](functionalities/font-helper.md), as is the `font_arrays` check that the firmware's font arrays [still match the font scripts](functionalities/font-helper.md#verifying-a-font-against-the-firmware). No test uses the network: it is only used to download the pinned tools and dependencies.

## Firmware build

The `firmware_build` job compiles the firmware and the reset sketch, so a change that does not compile fails the pipeline. It only proves that the code compiles; behavior is covered by the [firmware unit tests](#firmware-unit-tests).

### Layout and tools

- `arduino-cli` **1.6.1**, with the `deauther:esp8266` package **2.7.5** from the board manager URL in `arduino-cli.yaml`. CI verifies the `arduino-cli` archive against its SHA-256, so bump the version and the hash together.
- Each board is compiled on the generic `deauther:esp8266:generic` target, with the board name passed as a `-D` define, from which `A_config.h` selects the pins, display and LEDs.
- `.claude/scripts/check_firmware.sh` compiles the six boards below and then `Reset_Sketch/`. Board names given as arguments limit it to those boards.
- `utils/arduino-cli-compile.py` is a maintainer script for cutting release binaries. CI does not call it; it is tested with the [Python utilities](#python-utilities), against a fake `arduino-cli`.

### What is compiled

`Reset_Sketch/`, and `esp8266_deauther/` for six boards. Together they cover every LED and display type a supported board uses, and most other boards differ only in pin numbers, so compiling all of them would be much slower for little gain.

| Board | Covers |
| --- | --- |
| `NODEMCU` | Digital LED, no display |
| `DSTIKE_DEAUTHER_OLED` | Digital LED, SSD1306 display |
| `DISPLAY_EXAMPLE_SPI` | NeoPixel, SH1106 display over SPI |
| `DSTIKE_DEAUTHER_WATCH_V2` | NeoPixel, SH1106 display over I2C, real-time clock |
| `MALTRONICS` | DotStar LED |
| `LYASI_7W_E27_LAMP` | MY92 LED |

### CI job

`firmware_build`, on `cimg/base:2026.11`, installs `arduino-cli` and the board package (cached under a key holding both versions) and calls `.claude/scripts/check_firmware.sh`. It prints each build's flash and RAM sizes but enforces no limit. It fails when any of the six boards or the reset sketch does not compile.

> Folded from spec `docs/agents/specs/component-tests/specs.md` by #60.

## Firmware unit tests

GoogleTest tests cover the firmware, with the radio, the web server, the display, the buttons' pins and the real-time clock faked. They are compiled and run on the host machine, without a board.

### Layout and tools

- `tests/firmware/` holds the tests, one file per component, the CMake project and the stand-ins in `support/`. It is outside the sketch folder, so `arduino-cli` never compiles it.
- `CMakeLists.txt` builds the Arduino host library, the firmware library, the main test executable (`firmware_tests`), the [radio test executable](#radio-tests) (`radio_tests`), the [command line test executable](#command-line-tests) (`cli_tests`) and one executable per [display variant](#display-ui-tests) and [LED variant](#led-variants). `FetchContent` downloads GoogleTest **1.18.0** and the `deauther:esp8266` **2.7.5** package, both checked by SHA-256.
- The Arduino types (`String`, `Print`, `Stream`, `FS`, LittleFS in memory) are the real code and host mocks of that package, never copied into the repository or rewritten by hand: `String` has details that are easy to get wrong.
- The hand-written stand-ins are in `support/`:
  - the fake `WiFi` (`ESP8266WiFi.h`, whose networks each test sets), the SDK functions `functions.h` calls (`user_interface.h`), and a prelude header included before every file, which replaces the package's `mock.h`;
  - an in-memory `EEPROM.h`, which keeps its content until a test clears it and counts commits. The package's own mock is not used, since its `get()`/`put()` ignore the address;
  - `pins.h`, with `pinMode`, `digitalWrite`, `analogWrite` and `analogWriteRange` recording their calls, and `digitalRead` returning the level a test sets (`HIGH` by default);
  - an empty `config.h`, which the sketch's `debug.h` includes;
  - for the LED tests, the parts of `Attack` and `Scan` that `led.cpp` uses (`scan_attack.{h,cpp}`, driven by test flags) and fakes of the NeoPixel, DotStar and MY92xx libraries (`support/led/`).
- The sources are compiled with `-funsigned-char`, as on the ESP8266, and the sketch folder is searched last (`-idirafter`), so its `debug.h` does not hide the package's one.
- Sanitizers are off by default and enabled with the `FIRMWARE_TESTS_SANITIZE` CMake option. Leave them off until [#67](https://github.com/darthjee/esp8266_deauther/issues/67) is fixed, or out-of-bounds accesses abort the test binary.
- CI runs the default 64-bit build on Linux. The same commands also run on macOS, where `NamesEditTest.ReplaceOverwritesEveryField` currently fails.
- `.claude/scripts/check_firmware_tests.sh` builds in `tests/firmware/build/` and runs CTest, with coverage from `gcovr` when it is installed: a text summary, and a Cobertura report in `coverage/firmware/cobertura.xml` that leaves out the third-party libraries in `esp8266_deauther/src/`. A `gcovr` failure fails the script. See [Coverage reporting](#coverage-reporting).
- `tests/firmware/Dockerfile` and `docker-compose.yml` run that script locally, in the image of the CI job plus `gcovr` ([Running in Docker](#running-in-docker)).
- `report/unlisted_files.py` completes that report with the [files no test compiles](#files-no-test-compiles). The script first runs its tests (`report/test_unlisted_files.py`, Python `unittest`, standard library only), with or without `gcovr`.

### What is tested

- `SimpleList`, with items both smaller and larger than 24 bytes, which it swaps differently.
- `Clock`.
- The helpers in `functions.h`. `setWifiChannel` and `setOutputPower` are only compiled.
- `Names`, `SSIDs` and `Stations`, against the fake `WiFi`. `Accesspoints` is compiled for them but has no tests of its own.
- `settings`: `load()`, `reset()`, `save()`, `print()`, the content of `/settings.json`, and the getters and setters.
- `EEPROMHelper`: saving and loading objects, the boot counter and `format()`.
- `led`: `setup()` and `setColor()` for every driver, and `update()` and `setMode()` ([LED variants](#led-variants)).

- `Attack`, `Scan` and `wifi` ([Radio tests](#radio-tests)).
- `CLI` ([Command line tests](#command-line-tests)).
- `DisplayUI` ([Display UI tests](#display-ui-tests)).

The two sketches (`.ino`) have no unit tests: they are only compiled by the [firmware build](#firmware-build).

The firmware sources are tested as they are. A small extraction is acceptable when something cannot be tested otherwise, if behavior does not change.

### Radio tests

`radio_tests` compiles the real `Attack.cpp`, `Scan.cpp` and `wifi.cpp` with the `NODEMCU` define and links them with the firmware library. The three stay out of that library, because the LED executables define parts of `Attack` and `Scan` themselves. The package's `libraries/Wire` is on its include path, since `CLI.h` leads to `Wire.h`.

On top of the stand-ins above, it uses these from `support/`:

- the fake `WiFi` records the radio calls and takes a settable scan result, and the SDK stand-ins record the sent frames, the channel and the TX power;
- `radio_fakes.h`: the recorded frames, send failures and `fake::reset()`;
- `ESP8266WebServer.h` (keeps the registered handlers, so a test can call each route, and records the responses), `DNSServer.h`, `ESP8266mDNS.h`, `WiFiClient.h`, and `IPAddress.h`, since the package's one does not compile on the host;
- `radio_globals.{h,cpp}`: `attack` and `scan`;
- `fake_cli.cpp`: the fake `CLI`, the only faked firmware class of this executable, which records the commands `exec()` receives;
- `radio_fixture.h`: the shared fixture. It replaces the target lists instead of calling `removeAll()`, because of [#67](https://github.com/darthjee/esp8266_deauther/issues/67).

The tests (`attack_test.cpp`, `scan_test.cpp`, `wifi_test.cpp`) cover:

- `Attack`: starting, stopping and the timeout, the packet rates of each mode, targeting, channel handling, send failures, the deauth, disassociate, beacon and probe frames, and the status output;
- `Scan`: the modes and their transitions, the sniffer, packet statistics and channel hopping, `save()`, counting, selection and printing;
- `wifi`: the AP settings' validation, starting and stopping the AP, the routes, the web and language files from PROGMEM and from LittleFS, content types, and the not-found and captive portal answers. The real `webfiles.h` is compared with what is served.

Not covered: the failures of the writes `Scan::save()` appends after the first one, and `deauthAP()` and `deauthName()` with an invalid index, which would read a null pointer.

### Command line tests

`cli_tests` compiles the real `CLI.cpp`, `Attack.cpp`, `Scan.cpp`, `wifi.cpp` and `led.cpp` with the `NODEMCU` define and links them with the firmware library. The tests assert on observable effects: the serial output, the lists, settings and files, the recorded frames and the radio calls.

It reuses the radio stand-ins, except `fake_cli.cpp`, and adds:

- serial input through the package's mock UART (`Serial.begin()` and `uart_new_data()`), and serial output read by capturing stdout;
- `cli_fakes.{h,cpp}`: the parts of `DisplayUI` that `CLI.cpp` uses, `ESP.reset()`, which throws `fake::Reboot` so the test regains control, and the free heap and MAC address functions;
- `cli_host.h`, force-included into `CLI.cpp` only: `delay()` does nothing, and `millis()` is cut to 32 bits, as on the ESP8266;
- `oled_fakes.cpp` and `wire_fakes.cpp`: the parts of `OLEDDisplay` and `Wire` needed to construct `DisplayUI`;
- `cli_fixture.h`: the shared fixture.

The tests (`cli_*_test.cpp`) cover input handling, line splitting, the delay and script queue, and the command branches with their error messages.

### Display UI tests

The display executables compile the real `DisplayUI.cpp`, `Attack.cpp`, `Scan.cpp`, `wifi.cpp`, target lists and button library (`src/SimpleButton`). The tests drive the UI through its public members and buttons, and assert on the text and lines drawn, the font and alignment, the display on/off calls, the serial output, and the state of the lists, `scan` and `attack`. No pixels are compared.

`add_display_test()` in `CMakeLists.txt` builds one executable per compile-time variant that changes `DisplayUI`. CTest prefixes each test with the variant's name.

| Variant | Selected with | Covers |
| --- | --- | --- |
| `display` | `DSTIKE_DEAUTHER_OLED` | No real-time clock, no highlight LED, SSD1306 display |
| `display_watch` | `DSTIKE_DEAUTHER_WATCH_V2` | `RTC_DS3231` and `HIGHLIGHT_LED`, SH1106 display |

Neither board has a button B, so both variants define `BUTTON_B=3`, a pin neither uses. The vendored `Button.cpp` does not compile with Clang, so CMake builds a copy of it, generated in the build directory, with the case labels and one include rewritten.

On top of the radio stand-ins, the display executables use these from `support/`:

- `display_fakes.{h,cpp}`: an `OLEDDisplay` that records its calls, with a 0x0 geometry so the screen driver sends nothing, and the buttons' clock;
- `button_host.h`, force-included into `Button.cpp` only, so the tests control the `millis()` the buttons see;
- `rtc_fakes.{h,cpp}`: a `DS3231` whose time only moves when it is set;
- `wire_fakes.cpp`: the `Wire` stubs, shared with `cli_tests`;
- `display_fixture.h`: the shared fixture, with a fresh `DisplayUI` per test and helpers for the buttons and menus.

The tests (`display_menu_test.cpp`, `display_button_test.cpp`, `display_screen_test.cpp`, `display_power_clock_test.cpp`) cover the menus and their actions, the buttons in each display mode, the drawn screens, `on()`, `off()` and the display timeout, and setting the clock.

Not covered: `showDebugMessage()`, which nothing calls.

### Running in Docker

From the repository root:

```bash
docker compose -f tests/firmware/docker-compose.yml run --rm firmware_tests
```

Add `--build` after changing the `Dockerfile`. The repository is mounted into the container, and a volume covers `tests/firmware/build/`, so the container never reuses the host's CMake cache. The platform is not pinned, so Apple Silicon runs the arm64 image, while CI runs amd64.

### LED variants

`led.cpp` selects its driver at compile time, so `add_led_test()` in `CMakeLists.txt` builds it into one executable per variant, with that variant's defines. CTest prefixes each test with the variant's name, and `gcovr` merges the coverage of all of them.

| Variant | Selected with | Tests |
| --- | --- | --- |
| `none` | `NODEMCU` | `led_none_test.cpp` |
| `digital`, `digital_anode` | `DSTIKE_DEAUTHER_OLED`, with `LED_ANODE` false and true | `led_digital_test.cpp` |
| `rgb`, `rgb_anode` | `LED_RGB` and three pins, with `LED_ANODE` false and true (no board uses it) | `led_rgb_test.cpp` |
| `neopixel` | `DSTIKE_D_DUINO_B_V5_LED_RING` | `led_neopixel_test.cpp`, including the mode selection of `update()` and `setMode()` |
| `dotstar` | `MALTRONICS` | `led_dotstar_test.cpp` |
| `my92xx` | `LYASI_7W_E27_LAMP` | `led_my92_test.cpp` |

`led.cpp` includes the LED libraries by quoted relative path, which an include path cannot replace. Each fake is force-included (`-include`) and defines the real header's include guard, so the real header is skipped.

### Files no test compiles

`gcovr` only reports the files the tests compile, so the others would be missing instead of uncovered. The coverage report therefore lists every first-party firmware source, the uncompiled ones at 0%:

- every `.cpp` and `.ino` of `esp8266_deauther/` and `Reset_Sketch/`, and every header there with function bodies;
- never `esp8266_deauther/src/`, `webfiles.h`, `oui.h` or a header with only declarations.

The files are discovered, so a new source appears on its own. `gcovr` writes the real data to a JSON tracefile, `unlisted_files.py` writes a second one for the files missing from it, and `gcovr` merges both.

The line counts of the uncompiled files are approximate: every line counts except blank, comment-only, preprocessor and brace or punctuation-only lines. Once a test compiles a file, the real `gcovr` data replaces the approximation, and its line count changes.

### CI job

`firmware_tests`, on `cimg/base:2026.11`, installs `gcovr` and calls `.claude/scripts/check_firmware_tests.sh`, caching the two downloads. It fails when the tests do not compile or one of them fails.

> Folded from spec `docs/agents/specs/component-tests/specs.md` by #60.

## Web interface

ESLint and Jasmine check the web interface's scripts and translation files.

### Layout and tools

- `tests/web_interface/` holds `package.json` and `yarn.lock` (Yarn), the ESLint 9 flat config, the Jasmine config, the harness (`spec/support/harness.js`) and the specs. It must stay out of `web_interface/`, because the web converter embeds every `.js`, `.html` and `.css` file it finds there.
- The harness builds a jsdom page from the real HTML file and evaluates `site.js` and then the page's script in it, so the scripts stay plain browser scripts. `XMLHttpRequest` is stubbed: JSON and `.lang` requests return committed or spec-supplied data, and `run?cmd=` requests are recorded, which is what the specs assert for every action. Timers are driven by Jasmine's clock.
- Coverage is printed by `c8`, which can attribute the evaluated scripts to their files; `nyc` cannot. It also writes an LCOV report to `tests/web_interface/coverage/lcov.info` ([Coverage reporting](#coverage-reporting)).
- `.claude/scripts/check_web_interface.sh` runs the lint and the specs. It needs the dependencies installed with `yarn install --frozen-lockfile` from `tests/web_interface/`.
- The five served scripts are frozen as far as linting goes: their existing problems are tolerated by a config block scoped to those files, with each deviation documented in `eslint.config.js`, instead of by editing them. All other JavaScript is linted with the strict recommended set.

### What is tested

- ESLint runs on the five served scripts, the specs, the harness and the config itself.
- Each served script has a spec: `site.js`, `scan.js`, `ssids.js`, `attack.js` and `settings.js`.
- `lang.spec.js` checks that every `web_interface/lang/*.lang` file is valid JSON, has a `lang` key and has the same key set as `en.lang`.

Whether the generated web files match `web_interface/` is checked by the [Python utilities](#python-utilities) tests.

### CI job

`web_interface_checks`, on `darthjee/circleci_node:0.3.0`, installs the dependencies and calls `.claude/scripts/check_web_interface.sh`. It fails on a lint error or a failing spec.

> Folded from spec `docs/agents/specs/component-tests/specs.md` by #60.

## Python utilities

pytest tests cover the web converter, the vendor list updater and the compile script, and check that the committed web files are up to date.

### Layout and tools

```text
tests/utils/
  conftest.py                              REPO_ROOT, sys.path for two utilities, repo_copy fixture
  .coveragerc                              coverage configuration
  pytest.ini                               testpaths and warning filters
  requirements.txt                         pytest==9.0.1, pytest-cov==7.0.0
  web_converter/test_web_converter.py      the helpers, convert() and the CLI
  web_converter/test_generated_files.py    the outdated-files check
  vendor_list_updater/test_update_manuf.py the update_manuf.py cases
  vendor_list_updater/fixtures/manuf.sample
  compile_script/test_arduino_cli_compile.py the arduino-cli-compile.py cases
```

The utilities have no third-party runtime dependency; only the tests need the two pinned packages. `.claude/scripts/check_utils.sh` installs them, runs pytest, prints coverage and writes an LCOV report to `coverage/utils/lcov.info` ([Coverage reporting](#coverage-reporting)).

Coverage is measured over the whole `utils/` folder, so a new Python utility appears in the report on its own, at 0% until tested. `tests/utils/.coveragerc` sets `include_namespace_packages`, needed because the utility folders have no `__init__.py`, and omits the vendored `utils/web_converter/css_html_js_minify/`. `utils/old_web_converter/` holds no Python file, so it needs no entry.

### What is tested

- `webConverter.py`, mostly in-process through its functions, plus one subprocess run for the `--repopath` command line. Its output is repeatable: two runs produce identical files.
- The committed `esp8266_deauther/webfiles.h` and `data/web/` against `web_interface/`: the files are regenerated in a temporary copy and their decompressed content compared, since compressed bytes can differ between zlib versions. A change to `web_interface/` without regenerating them fails.
- `update_manuf.py`, against a small sample file read through a `file://` URL.
- `arduino-cli-compile.py`, run in-process with `runpy` in a temporary folder, with a fake `arduino-cli` first on `PATH`: the commands for each board, the renamed and removed files, skipped and failed boards, and that every board of its list is selected by `A_config.h`.

The vendored `css_html_js_minify` and the superseded `utils/old_web_converter/` are deliberately untested. `esp8266_deauther/oui.h` is not checked for freshness either: it comes from an external list that changes on its own.

### CI job

`utils_tests`, on `darthjee/circleci_python:0.2.0`, installs the requirements and calls `.claude/scripts/check_utils.sh`. It fails on a failing test, including outdated generated files.

> Folded from spec `docs/agents/specs/component-tests/specs.md` by #60.

## Coverage reporting

CircleCI reports the coverage of every test flow to Codacy, per commit and per pull request. No minimum is enforced.

### Reports

Each test job writes one report, at a path relative to the repository root:

| CI job | Component | Report | Format |
| --- | --- | --- | --- |
| `firmware_tests` | Firmware | `coverage/firmware/cobertura.xml` | Cobertura |
| `web_interface_checks` | Web interface | `tests/web_interface/coverage/lcov.info` | LCOV |
| `utils_tests` | Python utilities | `coverage/utils/lcov.info` | LCOV |
| `font_helper_tests` | [Font helper](functionalities/font-helper.md) | `utils/font_helper/coverage/lcov.info` | LCOV |

The font helper's report lists every `.rb` file of `utils/font_helper/`, including the ones no spec loads, except those under `spec/` and the one-off generator `fonts/random/generate.rb`. Installed gems are left out, and a new file appears on its own.

The paths inside a report are relative to the repository root, or absolute, in which case CI strips the checkout root before uploading. The font helper's formatter (`spec/support/absolute_lcov_formatter.rb`) writes absolute paths, because the gem's own paths are relative to `utils/font_helper/`.

The scripts in `.claude/scripts/` and the local specs need no Codacy token: only CI uploads.

### Upload

Codacy assembles a commit's coverage from partial reports, closed by one final call. `.circleci/config.yml` has two commands for it:

- `upload_codacy_coverage` runs after the tests of each of the four jobs. It fails when the report is missing or empty, prints some of its paths and uploads it with `report --partial`.
- `codacy_reporter` downloads Codacy's `get.sh` and runs the reporter, retrying up to 3 times. A persistent failure fails the job. The reporter binary is pinned with `CODACY_REPORTER_VERSION` and checksum-verified by `get.sh`; `get.sh` itself is not pinned.

The `coverage_final` job sends `final` once every uploading job has passed. The `font_helper` job definition is shared with `font_helper_checks` (RuboCop), so only the job that sets `upload_coverage` uploads.

### Token

`CODACY_PROJECT_TOKEN` is an environment variable of the CircleCI project, never committed. A build from a fork without the token skips the upload with a message; on any other build a missing token fails the job.

### Adding a test flow

A new test flow must write its report, call `upload_codacy_coverage` in its job and be added to the `requires` of `coverage_final`.

## Pending tests

A test that runs into a known bug is written for the correct behavior and left pending with the issue number: `GTEST_SKIP() << "Known bug #<n>"` in the firmware tests, `pending("Known bug #<n>")` in the Jasmine specs. CI stays green, and wrong behavior is never recorded as expected. Tests and bug fixes do not wait for each other: a fix made after the test exists removes the skip, or adds the missing test.

| Issue | Skipped case |
| --- | --- |
| [#61](https://github.com/darthjee/esp8266_deauther/issues/61) | Setting the clock does not carry minutes into or borrow them from the hour |
| [#62](https://github.com/darthjee/esp8266_deauther/issues/62) | Button B does not leave the clock display screens |
| [#63](https://github.com/darthjee/esp8266_deauther/issues/63) | `Clock`'s random mode does not cache the text at 00:00:00 |
| [#64](https://github.com/darthjee/esp8266_deauther/issues/64) | Without a real-time clock, the clock runs fast after boot |
| [#67](https://github.com/darthjee/esp8266_deauther/issues/67) | `SimpleList`: `search()` without a match, `add(0, item)`, `insert()` after a read, and `add()` after removing the only item |
| [#67](https://github.com/darthjee/esp8266_deauther/issues/67) | `SimpleList::getLast()` right after sorting items of 24 bytes or more |
| [#67](https://github.com/darthjee/esp8266_deauther/issues/67) | `SimpleList::moveToEnd()` on a single-item list |
| [#67](https://github.com/darthjee/esp8266_deauther/issues/67) | `str()`, `keyword()` and `searchVendor()` access memory out of bounds |
| [#67](https://github.com/darthjee/esp8266_deauther/issues/67) | `Stations::remove(ssid)` skips adjacent matches |
| [#67](https://github.com/darthjee/esp8266_deauther/issues/67) | The web server's `application/json` content type, which `str()` corrupts on the host. Other tests of JSON answers do not check the type |
| [#67](https://github.com/darthjee/esp8266_deauther/issues/67) | The display menu's access point clone, and the intro's first row, garbled by `str()` |
| [#68](https://github.com/darthjee/esp8266_deauther/issues/68) | A `displayTimeout` of 0 turns the display off |
| [#69](https://github.com/darthjee/esp8266_deauther/issues/69) | No button leaves the button test screen |
| [#72](https://github.com/darthjee/esp8266_deauther/issues/72) | The `.lang` check for `cn.lang`, `cs.lang`, `nl.lang`, `pl.lang` and `th.lang` |
| [#79](https://github.com/darthjee/esp8266_deauther/issues/79) | A `.gz` path requested directly gets the wrong content type |
| [#82](https://github.com/darthjee/esp8266_deauther/issues/82) | `settings::reset()` does not apply the autosave defaults |
| [#142](https://github.com/darthjee/esp8266_deauther/issues/142) | A quote or backslash in the SSID or password makes `/settings.json` invalid |
| [#143](https://github.com/darthjee/esp8266_deauther/issues/143) | `settings::print()` alters an SSID or password with commas, braces or quotes |
| [#144](https://github.com/darthjee/esp8266_deauther/issues/144) | A disabled digital LED (`LED_ANODE` false) is not turned off after boot |
| [#146](https://github.com/darthjee/esp8266_deauther/issues/146) | `/list` returns garbage and invalid JSON |
| [#147](https://github.com/darthjee/esp8266_deauther/issues/147) | With `attack_all_ch`, channel 0 is used and channel 11 never is |
| [#148](https://github.com/darthjee/esp8266_deauther/issues/148) | A probe request keeps the end of a longer SSID |
| [#149](https://github.com/darthjee/esp8266_deauther/issues/149) | An unknown scan mode leaves the scan running |
| [#150](https://github.com/darthjee/esp8266_deauther/issues/150) | `scan.json` does not escape station names |
| [#151](https://github.com/darthjee/esp8266_deauther/issues/151) | The captive portal option of `startap -cp` has no effect |
| [#153](https://github.com/darthjee/esp8266_deauther/issues/153) | Starting an attack while another runs leaves no attack active, from the command line or the display menu |
| [#154](https://github.com/darthjee/esp8266_deauther/issues/154) | `send deauth`, `beacon` and `probe` accept an invalid MAC address and transmit |
| [#155](https://github.com/darthjee/esp8266_deauther/issues/155) | `startap` names the wrong invalid parameter |
| [#156](https://github.com/darthjee/esp8266_deauther/issues/156) | `screen mode` with an unknown mode reports a change |
| [#157](https://github.com/darthjee/esp8266_deauther/issues/157) | `add ssid -ap` with an unknown id adds an empty SSID |
| [#158](https://github.com/darthjee/esp8266_deauther/issues/158) | `remove ssid` names the wrong SSID |
| [#159](https://github.com/darthjee/esp8266_deauther/issues/159) | `get ip` prints `true` |
| [#160](https://github.com/darthjee/esp8266_deauther/issues/160) | `set macSt`, `macAP` and `ip` report success for an invalid value |
| [#162](https://github.com/darthjee/esp8266_deauther/issues/162) | Removing the last access point, station or name keeps its detail menu open |
| [#163](https://github.com/darthjee/esp8266_deauther/issues/163) | Holding A to remove an SSID moves the cursor up |
| [#164](https://github.com/darthjee/esp8266_deauther/issues/164) | `screen off` is undone after a recent button press |
| [#165](https://github.com/darthjee/esp8266_deauther/issues/165) | The button test screen swaps the A and B labels |

> Folded from spec `docs/agents/specs/component-tests/specs.md` by #60.
