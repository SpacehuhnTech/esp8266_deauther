# Contributing

## Commit Guidelines

- **Atomic and unitary:** each commit represents a single logical change.
  - Good: `Add Clock::setMode`
  - Bad: `Add Clock::setMode and refactor DisplayUI menus`
- **No unrelated changes:** do not mix them in the same commit.
- **Separate refactoring:** whenever possible, keep refactoring apart from features and bug fixes.
- **Generated files:** commit them together with the source change that produced them.

## Pull Requests

- Open PRs against `main` of `darthjee/esp8266_deauther`, not the upstream repository.
- Include a clear summary of the purpose and changes.
- If the description cannot go directly in the PR, generate a file with it, but do not commit that file.

## Definition of Done for PRs

- The stated objective has been achieved.
- All relevant checks pass, including tests and linting where they exist.
- Coverage is as high as reasonably possible in `utils/font_helper/`.
- Firmware changes compile. The PR says which board they were tried on, or that they were not tried on hardware.
- Classes and methods have clear, focused responsibilities. Methods are small and do one thing; extract private helpers when one grows. For specs, refactor only excessive duplication.
- A PR that changes a functionality also updates its file in `docs/agents/functionalities/`, if it has one, and a PR that adds a functionality also adds it to `docs/agents/functionalities.md`.

```cpp
// Good: each method does one thing
String Clock::regularClockString(char hour, char minute) {
  return formatTime(hour) + ':' + formatTime(minute);
}

// Bad: one method formats, picks the font and draws
void Clock::run() { /* ... */ }
```

### CI Checks

CircleCI runs a `test` workflow on every branch and tag. Its `font_helper_tests` and `font_helper_checks` jobs run the font helper's real checks (RSpec, then RuboCop); its `font_arrays` job checks that the firmware's font arrays still match the font helper scripts (`.claude/scripts/check_fonts.sh`); its `firmware_build` job compiles the firmware and the reset sketch with `arduino-cli`; its `firmware_tests` job builds and runs the firmware's GoogleTest suite; its `web_interface_checks` job lints and tests the web interface's served scripts and `.lang` files (`.claude/scripts/check_web_interface.sh`); its `utils_tests` job tests the Python utilities (the web converter, the vendor list updater and the compile script) with pytest (`.claude/scripts/check_utils.sh`). These jobs run in parallel. The four test jobs print coverage in the job output and upload it to Codacy, and a `coverage_final` job closes the report once they have passed; the uploads need the `CODACY_PROJECT_TOKEN` environment variable of the CircleCI project. No minimum coverage is enforced; see [Coverage reporting](testing.md#coverage-reporting). Every job's check can also be run locally with a script in `.claude/scripts/`; see [Testing](testing.md) for what each component's tests cover. Run the checks for the folders you changed locally:

| Modified folder | Command |
| --- | --- |
| `esp8266_deauther/`, `Reset_Sketch/` | `.claude/scripts/check_firmware.sh` (needs `arduino-cli` 1.6.1 and the `deauther:esp8266` 2.7.5 package, matching what CI installs) and `.claude/scripts/check_firmware_tests.sh` (needs CMake 3.20 and a C++17 compiler; `gcovr` optional), since firmware changes can break the tests |
| `tests/firmware/` | `.claude/scripts/check_firmware_tests.sh` (needs CMake 3.20 and a C++17 compiler; `gcovr` optional), or in Docker: `docker compose -f tests/firmware/docker-compose.yml run --rm firmware_tests` |
| `web_interface/` | `.claude/scripts/check_web_interface.sh` (needs Yarn, with `tests/web_interface/node_modules/` installed via `yarn install --frozen-lockfile` from `tests/web_interface/`). Also run the web converter, then `.claude/scripts/check_firmware.sh`, since the generated web files must stay up to date |
| `tests/web_interface/` | `.claude/scripts/check_web_interface.sh` (needs Yarn, with `tests/web_interface/node_modules/` installed via `yarn install --frozen-lockfile` from `tests/web_interface/`) |
| `utils/web_converter/`, `utils/vendor_list_updater/`, `utils/arduino-cli-compile.py`, `tests/utils/` | `.claude/scripts/check_utils.sh` (installs `tests/utils/requirements.txt` itself; no separate setup needed) |
| `utils/font_helper/` | `.claude/scripts/check_font-helper.sh` and `.claude/scripts/check_fonts.sh` (need Docker) |
| `esp8266_deauther/src/esp8266-oled-ssd1306-4.1.0/OLEDDisplayFonts.h` | `.claude/scripts/check_fonts.sh` (needs Docker), besides the firmware checks |
| `.circleci/` | `circleci config validate` |

When **planning an issue**, end the plan with a step that lists the affected folders and the checks to run. Add new folders and their checks to this table.

> Folded from spec `docs/agents/specs/component-tests/specs.md` by #60.

## Code Organization

### File Responsibility: Class Declarers vs Scripts

Source files declare classes, namespaces or helpers and do not run logic on their own. The exceptions are entrypoints:

| Application | Entrypoint |
| --- | --- |
| Firmware | `esp8266_deauther/esp8266_deauther.ino` |
| Reset sketch | `Reset_Sketch/Reset_Sketch.ino` |
| Font helper | `utils/font_helper/font_helper.rb` |
| Python tools | The scripts in `utils/` |

Test files are exempt.

### File Naming

- **C++ classes:** CamelCase, matching the class (`Clock.h`, `Clock.cpp`).
- **C++ namespaces and helpers:** lowercase (`wifi.h`, `settings.h`, `led.h`).
- **Ruby:** `snake_case.rb`, with specs as `<name>_spec.rb`.

### Method Order: Public Before Private

Declare public members before private ones.

```cpp
class Clock {
  public:
    void setMode(CLOCK_MODE newMode);
  private:
    String formatTime(unsigned char time);
};
```

## Dependency Injection

New classes receive the data and collaborators they need as arguments, instead of loading settings or files themselves. Entrypoints and existing owners, such as `DisplayUI`, load data and pass it down. Existing firmware classes share globals declared in the sketch; do not refactor them as part of unrelated work.

```cpp
// Good: the caller passes the time in
String clockString(char hour, char minute, char second);

// Bad: the class reads the hardware clock itself
String clockString() { return format(DS3231().getMinute()); }
```

## Refactoring Guidelines

- **Reduce duplication:** move repeated code into a helper, and repeated spec setup into a factory.
- **Keep the fork mergeable:** avoid reformatting upstream code you are not otherwise changing.
