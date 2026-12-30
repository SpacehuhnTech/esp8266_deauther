# Graph Report - esp8266_deauther  (2026-12-30)

## Corpus Check
- Large corpus: 405 files · ~536,155 words. Semantic extraction will be expensive (many Claude tokens). Consider running on a subfolder.

## Summary
- 4627 nodes · 8218 edges · 266 communities (175 shown, 91 thin omitted)
- Extraction: 89% EXTRACTED · 11% INFERRED · 0% AMBIGUOUS · INFERRED: 929 edges (avg confidence: 0.85)
- Token cost: 0 input · 0 output

## Community Hubs (Navigation)
- Settings Storage
- ArduinoJson Core Header
- Station List
- Device Names List
- OLED UI Framework
- DS3231 RTC Driver
- OLED Display Driver
- SSID List
- Sniffer And MAC Tests
- LED Color Control
- Scan Sniff Tests
- Feature Docs
- Access Point Menu Tests
- Radio Fixture And Includes
- JSON Writer And Prettyfier
- Web Pages And Scripts
- PS2 Gamepad
- I2C Rotary Encoder
- MY92xx LED Driver
- SimpleButton Button
- Web Interface Tests
- CLI Command Execution
- Vendored jQuery
- CLI List Tests
- Display UI Menus
- Scan Engine
- Attack Behavior Tests
- Attack Engine
- CLI Attack Command Tests
- CSS Minifier
- Accesspoints List
- Rotary Encoder
- Web Server Fake
- Display Scroll Tests
- CLI Input Tests
- SimpleList Tests
- Agent And Project Docs
- NeoPixel Driver
- LED Strip Test Doubles
- DotStar Driver
- JSON Object And Array
- Analog Stick
- JSON Float Traits
- CLI System Tests
- CLI Settings Fixture
- Web Converter
- CLI Core
- Font Helper Docker Services
- GPIO Expander Button
- HTML Minifier
- SimpleList Container
- EEPROM Helper
- JSON Buffer Parsing
- Attack Frame Tests
- Display Timeout Tests
- Compile Script Tests
- JSON Dynamic Buffer
- Button Press Display Tests
- CSS HTML JS Minify CLI
- WiFi Access Point
- Command And Settings Reference
- SimpleList Search
- Unlisted Coverage Report
- Unlisted Coverage Tests
- JSON Key Lookup
- NeoPixel LED Tests
- JSON Variant Strings
- Display Test Fixture
- SH1106 Display Variants
- MCP23017 Expander
- Radio Scan Fixture
- SSD1306 Brzo Display
- Attack Frame Sending
- DisplayUI Drawing
- SPI Display And Pins
- JavaScript Minifier
- Random Font Generator
- JSON Static Buffer
- Display Fakes Geometry
- WiFi Scan Fake
- MY92xx Fake
- CircleCI Jobs
- OLED Font Formats
- Font Loader Command
- JSON String Traits
- SimpleButton Events
- Web JS Test Harness
- Font BitMap Operations
- Display Fixture Prelude
- JSON Parser
- Web Test Package Config
- Display Fake
- Font Image Writing
- Clock Module
- SimpleButton Headers
- Web Converter Tests
- Font Image Reading
- Font Array Writer
- Clock Font Tests
- Contributing And Board Support
- Clock And Font Docs
- JSON Variant Comparisons
- JSON List Nodes
- SimpleList Item Tests
- Display Button Tests
- Radio Power Fakes
- Attack Settings
- JSON Variant Subscripts
- JSON Flash String Traits
- DNS Server Fake
- EEPROM Fake
- Radio Fake
- Codacy Coverage Upload
- CLI Test Base
- Screen Modes
- Web Settings
- JSON Char Pointer Traits
- OLED Text Alignment
- OLED UI Frame State
- Switch Input
- Analog Button
- Web Language Specs
- RuboCop Config
- Font Binary Converter
- Font Character Builder
- Font Script Runner
- CircleCI Utils Tests
- CircleCI Coverage Upload
- Menu Nodes
- SSD1306 I2C Display
- Doubleclick Event
- PCF8574 Expander
- PCF8575 Expander
- Nightly Notify Workflow
- CLI Attack Fixtures
- Firmware CMake Build
- Firmware Test Docker
- Font Collection
- Font Image Reader
- CircleCI Run Steps
- JSON Arduino Stream Reader
- SSD1306 Wire Display
- Vendor List Tests
- Old Web Converter
- Command Line Docs
- ESP System Fakes
- JSON Variant Types
- JSON String Writer
- Click Event
- Network Test Helpers
- Display Power Clock Tests
- Font Character Writer
- Display Menu Tests
- SoftAP IP Fake
- Scan Page Specs
- Add Character Command
- Font Builder
- Vendor List Updater
- Coverage Finalize Job
- JSON Stream Reader
- Hold Event
- Create Font Command
- Write Image Command
- tags
- CLOCK_MODE
- printTo()
- MODE
- ap_settings_t
- stale.yml
- FakeNetwork
- FakeSoftAP
- Rtc
- eslint.config.js
- FontHelper::CharacterBinaryWritter
- FontHelper::Command
- FontHelper::Command::Crop
- placeholder
- AttackType
- Device
- PushEvent.h
- ReleaseEvent.h
- FontHelper::Command::RemoveRange
- WiFiMode_t
- Page
- attack.spec.js
- ssids.spec.js
- FontHelper::BitMap::Flipper
- FontHelper::Command::FlipHorizontally
- FontHelper::Command::FlipVertically
- FontHelper::Command::Remove
- esp8266.c
- Development Tools
- JsonParserBuilder
- SimpleListNode
- DynamicStringBuilder
- wifi_mode_t
- AbsoluteLcovFormatter
- CliStopTest
- fake_cli.cpp
- scripts
- fail()
- Array
- board_manager
- AP
- DefaultAllocator
- NonCopyable
- Predator digit glyphs (sparse stroke sym
- check_firmware.sh
- check_firmware_tests.sh
- check_font-helper.sh
- check_fonts.sh
- check_utils.sh
- check_web_interface.sh
- Hardware impact concern (boards, flash, 
- Code of Conduct
- Default issue template
- source/font_helper.rb
- Runtime Flow (unfilled placeholder)
- GNU General Public License v3 (Adafruit 
- Pull request template
- Utils Test Requirements (pytest, pytest-

## God Nodes (most connected - your core abstractions)
1. `TEST()` - 98 edges
2. `TEST_F()` - 87 edges
3. `OLEDDisplay` - 85 edges
4. `prntln()` - 84 edges
5. `DisplayUI` - 82 edges
6. `TEST_F()` - 75 edges
7. `Button` - 72 edges
8. `TEST_F()` - 70 edges
9. `TEST_F()` - 65 edges
10. `OLEDDisplayUi` - 62 edges

## Surprising Connections (you probably didn't know these)
- `MAC vendor lookup (oui.h binary search)` --references--> `searchVendor()`  [EXTRACTED]
  docs/agents/functionalities/target-lists.md → esp8266_deauther/functions.h
- `Gzipped PROGMEM web files` --references--> `handleFileRead()`  [EXTRACTED]
  docs/agents/functionalities/web-interface.md → esp8266_deauther/wifi.cpp
- `begin()` --calls--> `wifi_set_macaddr()`  [INFERRED]
  esp8266_deauther/wifi.cpp → tests/firmware/support/support.cpp
- `Captive portal` --references--> `startAP()`  [EXTRACTED]
  docs/agents/functionalities/web-interface.md → esp8266_deauther/wifi.cpp
- `Web Converter` --references--> `convert()`  [EXTRACTED]
  docs/agents/functionalities/development-tools/web-converter.md → utils/web_converter/webConverter.py

## Import Cycles
- None detected.

## Hyperedges (group relationships)
- **Specialist agent team with scoped ownership** — claude_agents_architect, claude_agents_firmware, claude_agents_web, claude_agents_font_helper [EXTRACTED 1.00]
- **GitHub issue templates** — github_issue_template_1_error_report, github_issue_template_2_question, github_issue_template_3_feature_request, github_issue_template_4_bug_report, github_issue_template_5_documentation [EXTRACTED 1.00]
- **User control interfaces: display, serial CLI, web** — docs_agents_architecture_displayui, docs_agents_architecture_cli, docs_agents_architecture_web_interface [EXTRACTED 1.00]
- **Tests sharing the Attack engine** — docs_agents_functionalities_attacks_deauth_deauth_attack, docs_agents_functionalities_attacks_beacon_beacon_attack, docs_agents_functionalities_attacks_probe_probe_attack, docs_agents_functionalities_attacks_attacks [EXTRACTED 1.00]
- **Clock screens** — docs_agents_functionalities_clock_regular_regular_clock, docs_agents_functionalities_clock_cryptic_cryptic_clock, docs_agents_functionalities_clock_predator_predator_clock, docs_agents_functionalities_clock_random_random_clock [EXTRACTED 1.00]
- **Font generation, install and verification pipeline** — docs_agents_functionalities_font_helper_font_script_format, docs_agents_functionalities_font_helper_pbm_column_transpose, docs_agents_functionalities_font_helper_font_txt_format, docs_agents_functionalities_font_helper_font_installation, docs_agents_functionalities_font_helper_font_verification [EXTRACTED 1.00]
- **Target lists sharing select/remove behaviour** — docs_agents_functionalities_target_lists_access_points_ap, docs_agents_functionalities_target_lists_stations_st, docs_agents_functionalities_target_lists_names_nm [EXTRACTED 1.00]
- **Test flows reporting coverage to Codacy** — docs_agents_testing_fwtests, docs_agents_testing_webtests, docs_agents_testing_pytests, docs_agents_testing_codacy [EXTRACTED 1.00]
- **Web pages driving firmware via /run and saved JSON** — docs_agents_functionalities_web_interface_run, docs_agents_functionalities_web_interface_savefetch, docs_agents_functionalities_web_interface_scan_ws, docs_agents_functionalities_web_interface_ssids_wss, docs_agents_functionalities_web_interface_settings_wse [INFERRED 0.85]
- **Host-Compiled Firmware Test Executables** — tests_firmware_cmakelists_firmware_tests, tests_firmware_cmakelists_radio_tests, tests_firmware_cmakelists_cli_tests, tests_firmware_cmakelists_add_led_test, tests_firmware_cmakelists_add_display_test [EXTRACTED 1.00]
- **Generated OLED Font Arrays** — utils_font_helper_fonts_crypt_output, utils_font_helper_fonts_crypt_36_output, utils_font_helper_fonts_predator_output, utils_font_helper_fonts_random_output, utils_font_helper_fonts_simplified_font, utils_font_helper_fonts_simplified_output, esp8266_deauther_src_esp8266_oled_ssd1306_4_1_0_readme_font_format [INFERRED 0.85]
- **Web UI control pages sharing navigation and site.js** — web_interface_scan_page, web_interface_ssids_page, web_interface_attack_page, web_interface_settings_page [EXTRACTED 1.00]
- **Target/SSID selection feeding the attacks** — web_interface_scan_target_scan, web_interface_ssids_ssid_list, web_interface_attack_deauth_attack, web_interface_attack_beacon_attack, web_interface_attack_probe_attack [INFERRED 0.85]

## Communities (266 total, 91 thin omitted)

### Community 0 - "Settings Storage"
Cohesion: 0.03
Nodes (66): loop(), setup(), getRandomMac(), access_point_settings_t, hidden, ip, password, ssid (+58 more)

### Community 1 - "ArduinoJson Core Header"
Cohesion: 0.03
Nodes (74): SimpleList<T>::get(), alias_cast_t, ArduinoJson::Internals::JsonParser<TReader, TWriter>::eat(), ArduinoJson::Internals::JsonParser<TReader, TWriter>::parseAnythingTo(), ArduinoJson::Internals::JsonParser<TReader, TWriter>::parseString(), DummyPrint, DynamicJsonBuffer, EnableIf (+66 more)

### Community 2 - "Station List"
Cohesion: 0.05
Nodes (15): Stations, changed, list, Station, ap, ch, mac, pkts (+7 more)

### Community 3 - "Device Names List"
Cohesion: 0.07
Nodes (7): prntln(), Names::load(), Names, changed, FILE_PATH, list, TEST()

### Community 4 - "OLED UI Framework"
Cohesion: 0.05
Nodes (40): AnimationDirection, SLIDE_DOWN, SLIDE_LEFT, SLIDE_RIGHT, SLIDE_UP, FrameCallback, IndicatorDirection, LEFT_RIGHT (+32 more)

### Community 5 - "DS3231 RTC Driver"
Cohesion: 0.07
Nodes (21): bcd2bin(), DS3231::getMinute(), DS3231::getSecond(), date2days(), DateTime, d, hh, m (+13 more)

### Community 6 - "OLED Display Driver"
Cohesion: 0.07
Nodes (19): OLEDDisplay::flipScreenVertically(), OLEDDisplay::init(), OLEDDisplay::sendInitCommands(), OLEDDisplay, buffer, displayBufferSize, displayHeight, displayWidth (+11 more)

### Community 7 - "SSID List"
Cohesion: 0.05
Nodes (15): SSIDs::load(), SSIDs, changed, FILE_PATH, list, randomInterval, randomMode, randomTime (+7 more)

### Community 8 - "Sniffer And MAC Tests"
Cohesion: 0.03
Nodes (5): macBroadcast(), macMulticast(), macValid(), setMac(), TEST()

### Community 9 - "LED Color Control"
Cohesion: 0.05
Nodes (32): LED mode priority (off, scan, attack, idle), LED_MODE, ATTACK, IDLE, OFF, SCAN, setColor(), setMode() (+24 more)

### Community 10 - "Scan Sniff Tests"
Cohesion: 0.04
Nodes (6): addSample(), contains(), frame(), readFileContent(), sniff(), TEST_F()

### Community 11 - "Feature Docs"
Cohesion: 0.06
Nodes (57): Packet rate graph with relative bar heights, Packet monitor, Sniffing stops the device access point, Scanning, scan.json persistence, Scan types (access points, stations, both, wifi), Promiscuous-mode sniffer, Autosave (+49 more)

### Community 13 - "Radio Fixture And Includes"
Cohesion: 0.09
Nodes (3): macStr(), Vendor List Updater README, Limited Top-1000 Vendor List (oui.h)

### Community 14 - "JSON Writer And Prettyfier"
Cohesion: 0.06
Nodes (15): Encoding, IndentedPrint, isNewLine, level, MAX_LEVEL, MAX_TAB_SIZE, sink, tabSize (+7 more)

### Community 15 - "Web Pages And Scripts"
Cohesion: 0.08
Nodes (51): data-translate translations, Web converter (minify and gzip web_interface into webfiles.h), @xdavidhu, Beacon attack, Deauth attack, Attack web page (attack.html), Probe attack, Warning landing page (index.html) (+43 more)

### Community 16 - "PS2 Gamepad"
Cohesion: 0.07
Nodes (35): PS2Gamepad::poll(), PS2Gamepad, analogLeft, analogRight, attPin, buttonData, circle, clockPin (+27 more)

### Community 17 - "I2C Rotary Encoder"
Cohesion: 0.08
Nodes (17): RotaryEncoderI2C, anticlockwise, button, clockwise, encoding, error, i2cAddress, interruptEnable (+9 more)

### Community 18 - "MY92xx LED Driver"
Cohesion: 0.05
Nodes (37): my92xx::getChannels(), my92xx::getState(), my92xx::_send(), my92xx::update(), my92xx, _channels, _chips, my92xx_cmd_bit_width_t (+29 more)

### Community 19 - "SimpleButton Button"
Cohesion: 0.06
Nodes (28): Button, button_enabled, button_inverted, button_pin, button_setup, clicks, defaultHoldInterval, defaultMinPushTime (+20 more)

### Community 20 - "Web Interface Tests"
Cohesion: 0.04
Nodes (7): contains(), languages(), repeated(), startAPWith(), status(), TEST_F(), writeContent()

### Community 21 - "CLI Command Execution"
Cohesion: 0.11
Nodes (42): appendFile(), b2a(), b2s(), bytesToStr(), checkFile(), copyFile(), eqls(), escape() (+34 more)

### Community 22 - "Vendored jQuery"
Cohesion: 0.07
Nodes (36): $a(), Ab(), B(), Ea(), fa(), fb(), g(), ga() (+28 more)

### Community 24 - "Display UI Menus"
Cohesion: 0.04
Nodes (46): DisplayUI::on(), DisplayUI, a, apListMenu, apMenu, attackMenu, b, beaconSelected (+38 more)

### Community 25 - "Scan Engine"
Cohesion: 0.08
Nodes (20): Scan::isScanning(), Scan, channelHop, continueStartTime, continueTime, deauths, FILE_PATH, list (+12 more)

### Community 27 - "Attack Engine"
Cohesion: 0.07
Nodes (28): Attack, apCount, attackStartTime, attackTime, beacon, beaconPacket, beaconPkts, deauth (+20 more)

### Community 29 - "CSS Minifier"
Cohesion: 0.07
Nodes (18): add_encoding(), _compile_props(), condense_border_none(), condense_floating_points(), condense_font_weight(), condense_hex_colors(), condense_multidimensional_zeros(), condense_std_named_colors() (+10 more)

### Community 30 - "Accesspoints List"
Cohesion: 0.12
Nodes (5): Accesspoints, changed, list, binSearchVendors(), searchVendor()

### Community 31 - "Rotary Encoder"
Cohesion: 0.08
Nodes (20): RotaryEncoder::update(), RotaryEncoder, anticlockwise, button, button_steps, clockwise, curState, inverted (+12 more)

### Community 32 - "Web Server Fake"
Cohesion: 0.08
Nodes (19): ESP8266WebServer, _args, begins, handled, handlers, _headers, notFound, port (+11 more)

### Community 33 - "Display Scroll Tests"
Cohesion: 0.06
Nodes (6): centered(), DisplayScreenTest, DisplayScrollTest, name, TEST_F(), Texts

### Community 36 - "Agent And Project Docs"
Cohesion: 0.06
Nodes (33): AGENTS.md project instructions, Commit attribution via arcanum config, Specs convention (forward-looking designs), architect agent, firmware agent, Firmware unit tests (GoogleTest, faked hardware), font-helper agent, web agent (+25 more)

### Community 37 - "NeoPixel Driver"
Cohesion: 0.08
Nodes (14): Adafruit_NeoPixel, Adafruit_NeoPixel::Adafruit_NeoPixel(), begun, bOffset, brightness, endTime, gOffset, numBytes (+6 more)

### Community 38 - "LED Strip Test Doubles"
Cohesion: 0.08
Nodes (16): allPixels(), TEST(), Adafruit_DotStar, Adafruit_NeoPixel, Color, Strip, strip(), begins (+8 more)

### Community 39 - "DotStar Driver"
Cohesion: 0.11
Nodes (12): Adafruit_DotStar, Adafruit_DotStar::Adafruit_DotStar(), bOffset, brightness, clockPin, dataPin, gOffset, numLEDs (+4 more)

### Community 40 - "JSON Object And Array"
Cohesion: 0.07
Nodes (32): add(), add_impl(), ArduinoJson::Internals::JsonParser<TReader, TWriter>::parseArray(), ArduinoJson::Internals::JsonParser<TReader, TWriter>::parseObject(), ArduinoJson::Internals::JsonSerializer<Writer>::serialize(), ArduinoJson::JsonBuffer::createArray(), ArduinoJson::JsonBuffer::createObject(), asObject() (+24 more)

### Community 41 - "Analog Stick"
Cohesion: 0.08
Nodes (14): AnalogStick, button, buttonPin, down, left, logic, right, tolerance (+6 more)

### Community 42 - "JSON Float Traits"
Cohesion: 0.09
Nodes (15): alias_cast(), FloatParts, decimal, decimalPlaces, exponent, integral, FloatTraits<T, 4 /*32bits*/>, exponent_max (+7 more)

### Community 43 - "CLI System Tests"
Cohesion: 0.07
Nodes (3): CliFileTest, CliSystemTest, TEST_F()

### Community 44 - "CLI Settings Fixture"
Cohesion: 0.07
Nodes (12): getLEDSettings(), getSnifferSettings(), led_settings_t, enabled, setLEDSettings(), setSnifferSettings(), sniffer_settings_t, channel_time (+4 more)

### Community 45 - "Web Converter"
Cohesion: 0.09
Nodes (12): repo_copy(), _parse_webfiles(), _relative_file_names(), test_generated_data_web_matches_the_committed_tree(), test_generated_webfiles_h_matches_the_committed_one(), collect_sources(), convert(), add_file() (+4 more)

### Community 46 - "CLI Core"
Cohesion: 0.12
Nodes (13): CLI, delayed, delayStartTime, delayTime, enabled, execPath, Keyword, alt (+5 more)

### Community 47 - "Font Helper Docker Services"
Cohesion: 0.08
Nodes (30): build, build, command, container_name, image, volumes, command, container_name (+22 more)

### Community 48 - "GPIO Expander Button"
Cohesion: 0.11
Nodes (11): ButtonGPIOExpander, ButtonGPIOExpander::ButtonGPIOExpander(), pcf, ButtonGPIOExpander::update(), ButtonPullupGPIOExpander, ButtonPullupGPIOExpander::ButtonPullupGPIOExpander(), RotaryEncoder::RotaryEncoder(), GPIOExpander (+3 more)

### Community 49 - "HTML Minifier"
Cohesion: 0.12
Nodes (14): condense_whitespace(), condense_zero_units(), normalize_rgb_colors_to_hex(), remove_empty_rules(), remove_url_quotes(), unquote_selectors(), clean_unneeded_html_tags(), condense_html_whitespace() (+6 more)

### Community 50 - "SimpleList Container"
Cohesion: 0.08
Nodes (8): SimpleList, isCached, lastIndexGot, lastNodeGot, listBegin, listEnd, listSize, sorted

### Community 51 - "EEPROM Helper"
Cohesion: 0.10
Nodes (8): boot, boot_num, magic_num, EEPROMHelper, EEPROMHelperTest, storeBootNum(), storedBoot(), TEST_F()

### Community 52 - "JSON Buffer Parsing"
Cohesion: 0.10
Nodes (9): JsonBuffer, JsonBufferBase, List, _buffer, _firstNode, makeParser(), ValueSaver, ValueSaver<
    Char*, typename EnableIf<!StringTraits<Char*>::should_duplicate>::type> (+1 more)

### Community 53 - "Attack Frame Tests"
Cohesion: 0.12
Nodes (23): allModes(), beaconMode(), beaconSSID(), begin(), deauthAllMode(), deauthedAccesspoints(), deauthMode(), framesOfType() (+15 more)

### Community 55 - "Compile Script Tests"
Cohesion: 0.14
Nodes (12): _binary_names(), _compile_args(), compile_run(), CompileRun, _expected_calls(), _script_boards(), test_compiles_every_board_in_order_after_cleaning_the_cache(), test_every_board_is_configured_in_a_config() (+4 more)

### Community 56 - "JSON Dynamic Buffer"
Cohesion: 0.11
Nodes (14): DynamicJsonBufferBase, _allocator, Block, data, EmptyBlock, capacity, next, size (+6 more)

### Community 58 - "CSS HTML JS Minify CLI"
Cohesion: 0.13
Nodes (9): main(), make_arguments_parser(), prefixer_extensioner(), prepare(), process_multiple_files(), process_single_css_file(), process_single_html_file(), process_single_js_file() (+1 more)

### Community 59 - "WiFi Access Point"
Cohesion: 0.19
Nodes (17): String, _str, begin(), getContentType(), getMode(), handleFileRead(), sendProgmem(), setCaptivePortal() (+9 more)

### Community 60 - "Command And Settings Reference"
Cohesion: 0.10
Nodes (25): Serial Commands Reference, attack Command (beacon, deauth, deauthall, probe), draw Packet Monitor Command, SPIFFS File Commands (print, delete, replace, copy, rename, format), get / set / reset Setting Commands, led Command, add / replace / remove SSID and Name Commands, load / save Commands (+17 more)

### Community 62 - "Unlisted Coverage Report"
Cohesion: 0.13
Nodes (9): ExecutableLinesTest, code_lines(), executable_lines(), has_function_bodies(), listed_files(), main(), read_source(), strip_comments() (+1 more)

### Community 63 - "Unlisted Coverage Tests"
Cohesion: 0.16
Nodes (5): CandidateFilesTest, MainTest, RepositoryTestCase, UnlistedTracefileTest, candidate_files()

### Community 64 - "JSON Key Lookup"
Cohesion: 0.11
Nodes (18): containsKey(), copyTo(), findKey(), get(), get_impl(), is(), is_impl(), remove() (+10 more)

### Community 65 - "NeoPixel LED Tests"
Cohesion: 0.11
Nodes (5): allPixels(), color(), LedModeTest, TEST(), TEST_F()

### Community 66 - "JSON Variant Strings"
Cohesion: 0.10
Nodes (16): ArduinoJson::Internals::JsonParser<TReader, TWriter>::parseArrayTo(), ArduinoJson::Internals::JsonParser<TReader, TWriter>::parseObjectTo(), ArduinoJson::Internals::JsonParser<TReader, TWriter>::parseStringTo(), double_with_n_digits(), float_with_n_digits(), JsonPair, key, value (+8 more)

### Community 67 - "Display Test Fixture"
Cohesion: 0.19
Nodes (3): DisplayTest, ui, setLevel()

### Community 68 - "SH1106 Display Variants"
Cohesion: 0.10
Nodes (8): SH1106Brzo, _address, _scl, _sda, SH1106Wire, _address, _scl, _sda

### Community 69 - "MCP23017 Expander"
Cohesion: 0.22
Nodes (7): MCP23017::read(), MCP23017::toggle(), MCP23017, MCP23017::MCP23017(), pinData, pinModes, pinPullups

### Community 70 - "Radio Scan Fixture"
Cohesion: 0.11
Nodes (9): AttackTest, ScanTest, s, FakeMDNS, names, RadioTest, fs, reset() (+1 more)

### Community 71 - "SSD1306 Brzo Display"
Cohesion: 0.11
Nodes (8): OLEDDISPLAY_COLOR, BLACK, INVERSE, WHITE, SSD1306Brzo, _address, _scl, _sda

### Community 72 - "Attack Frame Sending"
Cohesion: 0.20
Nodes (10): attackTimeout Setting, Attacks (shared Attack engine), Beacon Test, Deauth-all Mode, Deauth Test, Per-Second Packet Budget (updateCounter), Probe Test, Attack::Attack() (+2 more)

### Community 73 - "DisplayUI Drawing"
Cohesion: 0.21
Nodes (3): DisplayUI::off(), DisplayUI::showDebugMessage(), center()

### Community 74 - "SPI Display And Pins"
Cohesion: 0.10
Nodes (10): DisplayUI::setupLED(), Adafruit_DotStar::sw_spi_end(), SH1106Spi, _dc, _rst, SSD1306Spi, _cs, _dc (+2 more)

### Community 75 - "JavaScript Minifier"
Cohesion: 0.12
Nodes (7): condense_semicolons(), force_single_line_js(), JavascriptMinify, js_minify(), js_minify_keep_comments(), remove_commented_lines(), simple_replacer_js()

### Community 77 - "JSON Static Buffer"
Cohesion: 0.14
Nodes (8): round_size_up(), StaticJsonBuffer, _buffer, StaticJsonBufferBase, _buffer, String, _parent, _start

### Community 78 - "Display Fakes Geometry"
Cohesion: 0.10
Nodes (6): OLEDDISPLAY_GEOMETRY, GEOMETRY_128_32, GEOMETRY_128_64, GEOMETRY_RAWMODE, OLEDDisplay::setGeometry(), OLEDDisplay::setGeometry()

### Community 79 - "WiFi Scan Fake"
Cohesion: 0.10
Nodes (9): FakeWiFiScan, disconnects, modes, networks, persistentCalls, scanResult, scans, softAPConfigs (+1 more)

### Community 80 - "MY92xx Fake"
Cohesion: 0.14
Nodes (14): My92, my92(), channels, chips, dcki, di, model, state (+6 more)

### Community 81 - "CircleCI Jobs"
Cohesion: 0.13
Nodes (18): image, docker, filters, docker, filters, working_directory, docker, jobs (+10 more)

### Community 82 - "OLED Font Formats"
Cohesion: 0.16
Nodes (19): ThingPulse OLED SSD1306 Driver README, OLED Font Array Format, Display Hardware Abstraction (I2C Wire, BRZO, SPI), OLEDDisplay Drawing API, OLEDDisplayUi Frames and Overlays Library, Crypt 24x36 Font Array (digits and colon), Crypt 24x24 Font Array (digits and colon), Predator 32x24 Font Array (digits) (+11 more)

### Community 83 - "Font Loader Command"
Cohesion: 0.11
Nodes (7): FontHelper, FontHelper::Command, FontHelper::Command::Open, FontHelper, FontHelper::FileLoader, FontHelper, FontHelper::FontLoader

### Community 84 - "JSON String Traits"
Cohesion: 0.11
Nodes (8): StdStringTraits, has_append, has_equals, Reader, should_duplicate, StringTraits<std::string, void>, StringTraits<String, void>, StringTraits<StringSumHelper, void>

### Community 85 - "SimpleButton Events"
Cohesion: 0.14
Nodes (8): Event::getInterval(), Event::getMinPushTime(), Event::getMinReleaseTime(), Event::getMode(), Event::getTimeSpan(), Event::run(), Event, next

### Community 86 - "Web JS Test Harness"
Cohesion: 0.13
Nodes (12): createXhrStub(), ERROR, evalScript(), fs, JS_DIR, { JSDOM }, loadPage(), path (+4 more)

### Community 87 - "Font BitMap Operations"
Cohesion: 0.12
Nodes (5): FontHelper, FontHelper::BitMap, FontHelper::BitMap::BinaryOperations, FontHelper, FontHelper::BitMap

### Community 89 - "JSON Parser"
Cohesion: 0.13
Nodes (5): JsonParser, _buffer, _nestingLimit, _reader, _writer

### Community 90 - "Web Test Package Config"
Cohesion: 0.16
Nodes (16): c8, eslint, @eslint/js, globals, jasmine, jsdom, description, devDependencies (+8 more)

### Community 91 - "Display Fake"
Cohesion: 0.12
Nodes (16): Display, alignment, clears, contrast, flips, font, inits, lines (+8 more)

### Community 92 - "Font Image Writing"
Cohesion: 0.13
Nodes (5): FontHelper, FontHelper::Command, FontHelper::Command::WriteImages, FontHelper, FontHelper::ImageWritter

### Community 93 - "Clock Module"
Cohesion: 0.30
Nodes (5): Filled-Square Digit Encoding, Clock, font, lastTime, lastTimeString

### Community 95 - "Web Converter Tests"
Cohesion: 0.15
Nodes (6): test_generate_lists_raises_before_writing_when_a_line_has_no_tab(), _snapshot(), test_cli_contract_regenerates_the_tree(), test_convert_is_repeatable(), test_gzip_bytes_round_trips_through_gzip_decompress(), test_load_minifiers_raises_systemexit_when_the_minifier_is_missing()

### Community 96 - "Font Image Reading"
Cohesion: 0.14
Nodes (6): FontHelper, FontHelper::Command, FontHelper::Command::ReadImage, FontHelper, FontHelper::Command, FontHelper::Command::ReadImages

### Community 97 - "Font Array Writer"
Cohesion: 0.16
Nodes (5): FontHelper, FontHelper::Command, FontHelper::Command::Write, FontHelper, FontHelper::FontWritter

### Community 98 - "Clock Font Tests"
Cohesion: 0.15
Nodes (3): filledSquares(), fontMatches(), TEST()

### Community 99 - "Contributing And Board Support"
Cohesion: 0.16
Nodes (10): CircleCI Test Workflow and Local Check Scripts, Contributing Guidelines, Folder Structure, tests/ Folder and Agent Ownership, utils/ Development Tools Folder, Adding a New Board, Board Support, Build-time Board Selection (A_config.h) (+2 more)

### Community 100 - "Clock And Font Docs"
Cohesion: 0.22
Nodes (15): Cached Clock Text, Clock, Cryptic Clock, DS3231 or Software Clock Timekeeping, Predator Clock, Random Clock, Regular Clock, Set Time Mode (+7 more)

### Community 101 - "JSON Variant Comparisons"
Cohesion: 0.20
Nodes (7): IsBaseOf, IsVariant, JsonVariantBase, JsonVariantComparisons, JsonVariantOr, JsonVariantTag, operator==()

### Community 102 - "JSON List Nodes"
Cohesion: 0.13
Nodes (8): JsonBufferAllocated, ListConstIterator, _node, ListIterator, _node, ListNode, content, next

### Community 103 - "SimpleList Item Tests"
Cohesion: 0.16
Nodes (10): ItemTypes, LargeItem, padding, value, makeItem(), SimpleListTest, list, SmallItem (+2 more)

### Community 104 - "Display Button Tests"
Cohesion: 0.19
Nodes (4): DisplayButtonTest, Texts, DisplayMenuTest, apId

### Community 105 - "Radio Power Fakes"
Cohesion: 0.15
Nodes (7): setOutputPower(), system_phy_set_max_tpw(), wifi_send_pkt_freedom(), wifi_set_channel(), wifi_set_macaddr(), wifi_set_opmode(), TEST()

### Community 106 - "Attack Settings"
Cohesion: 0.14
Nodes (13): attack_settings_t, attack_all_ch, beacon_interval, deauth_reason, deauths_per_target, probe_frames_per_ssid, random_tx, timeout (+5 more)

### Community 107 - "JSON Variant Subscripts"
Cohesion: 0.18
Nodes (7): asArray(), JsonVariantSubscripts, JsonArraySubscript, operator JsonArray &(), operator JsonObject &(), set(), strdup()

### Community 108 - "JSON Flash String Traits"
Cohesion: 0.18
Nodes (6): StringTraits<const __FlashStringHelper*, void>, has_append, has_equals, Reader, _ptr, should_duplicate

### Community 109 - "DNS Server Fake"
Cohesion: 0.16
Nodes (10): DNSReplyCode, NoError, NonExistentDomain, DNSServer, domain, errorReplyCode, ip, port (+2 more)

### Community 110 - "EEPROM Fake"
Cohesion: 0.19
Nodes (4): EEPROMClass, CAPACITY, commitCount, content

### Community 111 - "Radio Fake"
Cohesion: 0.15
Nodes (12): MacAddr, interface, mac, Radio, channel, channels, frames, macs (+4 more)

### Community 112 - "Codacy Coverage Upload"
Cohesion: 0.15
Nodes (13): type, parameters, steps, commands, codacy_reporter, upload_codacy_coverage, args, report (+5 more)

### Community 113 - "CLI Test Base"
Cohesion: 0.26
Nodes (3): CliTest, console, Contains()

### Community 114 - "Screen Modes"
Cohesion: 0.17
Nodes (12): DISPLAY_MODE, BUTTON_TEST, CLOCK, CLOCK_DISPLAY, INTRO, LOADSCAN, MENU, OFF (+4 more)

### Community 115 - "Web Settings"
Cohesion: 0.18
Nodes (11): getWebSettings(), setWebSettings(), web_settings_t, captive_portal, enabled, lang, use_spiffs, copyWebFiles() (+3 more)

### Community 116 - "JSON Char Pointer Traits"
Cohesion: 0.15
Nodes (7): CharPointerTraits, has_append, has_equals, Reader, _ptr, should_duplicate, StringTraits<TChar*, typename EnableIf<IsChar<TChar>::value>::type>

### Community 117 - "OLED Text Alignment"
Cohesion: 0.15
Nodes (12): OLEDDISPLAY_TEXT_ALIGNMENT, TEXT_ALIGN_CENTER, TEXT_ALIGN_CENTER_BOTH, TEXT_ALIGN_LEFT, TEXT_ALIGN_RIGHT, OLEDDisplay::setTextAlignment(), Text, alignment (+4 more)

### Community 118 - "OLED UI Frame State"
Cohesion: 0.15
Nodes (12): FrameState, FIXED, IN_TRANSITION, OLEDDisplayUiState, currentFrame, frameState, frameTransitionDirection, isIndicatorDrawen (+4 more)

### Community 119 - "Switch Input"
Cohesion: 0.24
Nodes (5): Switch::update(), Switch, button, Switch::Switch(), tmpState

### Community 120 - "Analog Button"
Cohesion: 0.23
Nodes (4): ButtonAnalog, maxValue, minValue, value

### Community 121 - "Web Language Specs"
Cohesion: 0.17
Nodes (7): fs, LANG_DIR, path, PENDING_FILES, fs, path, WEB_INTERFACE_DIR

### Community 122 - "RuboCop Config"
Cohesion: 0.15
Nodes (12): AllCops, NewCops, TargetRubyVersion, Naming/VariableNumber, Enabled, require, RSpec/MultipleMemoizedHelpers, Enabled (+4 more)

### Community 123 - "Font Binary Converter"
Cohesion: 0.18
Nodes (5): FontHelper, FontHelper::BinaryConverter, FontHelper, FontHelper::BitMap, FontHelper::BitMap::BitOperations

### Community 124 - "Font Character Builder"
Cohesion: 0.17
Nodes (4): FontHelper, FontHelper::CharacterBuilder, FontHelper, FontHelper::Character

### Community 125 - "Font Script Runner"
Cohesion: 0.18
Nodes (4): FontHelper, FontHelper::ScriptContext, FontHelper, FontHelper::Script

### Community 126 - "CircleCI Utils Tests"
Cohesion: 0.23
Nodes (12): steps, utils_tests, keys, key, paths, restore_cache, save_cache, upload_codacy_coverage (+4 more)

### Community 127 - "CircleCI Coverage Upload"
Cohesion: 0.17
Nodes (12): name, parameters, script, step_name, upload_coverage, working_directory, font_helper, script (+4 more)

### Community 128 - "Menu Nodes"
Cohesion: 0.18
Nodes (9): Menu, build, list, parentMenu, selected, MenuNode, click, getStr (+1 more)

### Community 129 - "SSD1306 I2C Display"
Cohesion: 0.20
Nodes (5): SSD1306I2C, _address, _i2c, _scl, _sda

### Community 130 - "Doubleclick Event"
Cohesion: 0.23
Nodes (5): DoubleclickEvent, DoubleclickEvent::DoubleclickEvent(), minPushTime, minReleaseTime, timeSpan

### Community 131 - "PCF8574 Expander"
Cohesion: 0.24
Nodes (6): PCF8574::read(), PCF8574::toggle(), PCF8574, data, PCF8574::PCF8574(), pinModeMask

### Community 132 - "PCF8575 Expander"
Cohesion: 0.24
Nodes (6): PCF8575::read(), PCF8575::toggle(), PCF8575, data, PCF8575::PCF8575(), pinModeMask

### Community 133 - "Nightly Notify Workflow"
Cohesion: 0.17
Nodes (11): jobs, notify-nightly, name, name, runs-on, steps, on, push (+3 more)

### Community 134 - "CLI Attack Fixtures"
Cohesion: 0.20
Nodes (5): CliApTest, CliAttackTest, CliScanTest, CliScreenTest, CliSendTest

### Community 135 - "Firmware CMake Build"
Cohesion: 0.35
Nodes (12): Firmware Tests CMake Build, add_display_test Per-Variant DisplayUI Tests, add_led_test Per-Variant LED Tests, Deauther ESP8266 Arduino Core 2.7.5, arduino_host Host Mock Library, Patched SimpleButton Button.cpp Copy, cli_tests Executable, Coverage and Sanitizer Build Options (+4 more)

### Community 136 - "Firmware Test Docker"
Cohesion: 0.17
Nodes (11): context, dockerfile, build, command, environment, image, volumes, services (+3 more)

### Community 139 - "CircleCI Run Steps"
Cohesion: 0.20
Nodes (11): path, steps, steps, command, name, working_directory, checkout, run (+3 more)

### Community 140 - "JSON Arduino Stream Reader"
Cohesion: 0.24
Nodes (7): ArduinoStreamTraits, has_append, has_equals, Reader, _current, _next, StringTraits<
    TStream,
    typename EnableIf<
        IsBaseOf<Stream, typename RemoveReference<TStream>::type>::value>::type>

### Community 141 - "SSD1306 Wire Display"
Cohesion: 0.24
Nodes (5): SSD1306Wire, _address, _doI2cAutoInit, _scl, _sda

### Community 143 - "Vendor List Tests"
Cohesion: 0.33
Nodes (6): _extract_array_body(), _parse_byte_rows(), test_generate_files_writes_one_mac_row_per_mac_with_its_vendor_index(), test_generate_files_writes_one_null_padded_vendor_row_per_vendor(), test_generate_lists_skips_comments_blanks_and_long_prefixes(), test_generate_lists_with_small_orders_vendors_by_descending_oui_count_without_shortening()

### Community 144 - "Old Web Converter"
Cohesion: 0.27
Nodes (10): ascii2hexCstyle(), constFileName(), minify_html_css(), minify_js(), convert_all.sh script, Text to Byte Array Converter Page, convert, convertToHex (+2 more)

### Community 145 - "Command Line Docs"
Cohesion: 0.24
Nodes (9): /autostart.txt Autostart Script, Script Command Queue, Serial Command Line, Web /run Endpoint, Display and Buttons, Display Timeout, DisplayUI Display Modes, Menu System (Menu and MenuNode) (+1 more)

### Community 146 - "ESP System Fakes"
Cohesion: 0.20
Nodes (5): EspClass::reset(), Reboot, resetCli(), system_get_free_heap_size(), wifi_get_macaddr()

### Community 148 - "JSON Variant Types"
Cohesion: 0.20
Nodes (10): JsonVariantType, JSON_ARRAY, JSON_BOOLEAN, JSON_FLOAT, JSON_NEGATIVE_INTEGER, JSON_OBJECT, JSON_POSITIVE_INTEGER, JSON_STRING (+2 more)

### Community 149 - "JSON String Writer"
Cohesion: 0.22
Nodes (5): StringWriter, _ptr, String, _startPtr, _writePtr

### Community 150 - "Click Event"
Cohesion: 0.27
Nodes (4): ClickEvent, ClickEvent::ClickEvent(), minPushTime, minReleaseTime

### Community 151 - "Network Test Helpers"
Cohesion: 0.27
Nodes (6): addAccesspoint(), addNetwork(), addStation(), macOf(), macText(), PrintTo()

### Community 154 - "Display Menu Tests"
Cohesion: 0.22
Nodes (7): ClockEntry, entry, font, mode, size, counted(), Texts

### Community 155 - "SoftAP IP Fake"
Cohesion: 0.22
Nodes (6): FakeSoftAPConfig, gateway, ip, netmask, IPAddress, _bytes

### Community 156 - "Scan Page Specs"
Cohesion: 0.22
Nodes (3): fs, path, WEB_INTERFACE_DIR

### Community 157 - "Add Character Command"
Cohesion: 0.25
Nodes (3): FontHelper, FontHelper::Command, FontHelper::Command::AddCharacter

### Community 159 - "Vendor List Updater"
Cohesion: 0.43
Nodes (5): generate_files(), generate_lists(), main(), padhex(), parse_options()

### Community 160 - "Coverage Finalize Job"
Cohesion: 0.25
Nodes (8): args, step_name, docker, filters, requires, steps, coverage_final, codacy_reporter

### Community 161 - "JSON Stream Reader"
Cohesion: 0.36
Nodes (3): Reader, _current, _next

### Community 162 - "Hold Event"
Cohesion: 0.32
Nodes (3): HoldEvent, HoldEvent::HoldEvent(), interval

### Community 163 - "Create Font Command"
Cohesion: 0.25
Nodes (3): FontHelper, FontHelper::Command, FontHelper::Command::CreateFont

### Community 164 - "Write Image Command"
Cohesion: 0.29
Nodes (3): FontHelper, FontHelper::Command, FontHelper::Command::WriteImage

### Community 165 - "tags"
Cohesion: 0.29
Nodes (7): tags, docker, filters, steps, filters, firmware_build, filters

### Community 166 - "CLOCK_MODE"
Cohesion: 0.29
Nodes (6): CLOCK_MODE, CRYPTIC, PREDATOR, RANDOM, REGULAR, SET

### Community 167 - "printTo()"
Cohesion: 0.33
Nodes (3): as(), printTo(), StreamPrintAdapter

### Community 168 - "MODE"
Cohesion: 0.29
Nodes (7): MODE, CLICKED, DOUBLECLICKED, HOLDING, NONE, PUSHED, RELEASED

### Community 169 - "ap_settings_t"
Cohesion: 0.29
Nodes (7): ap_settings_t, captive_portal, channel, hidden, password, path, ssid

### Community 170 - "stale.yml"
Cohesion: 0.29
Nodes (6): closeComment, daysUntilClose, daysUntilStale, exemptLabels, markComment, staleLabel

### Community 171 - "FakeNetwork"
Cohesion: 0.29
Nodes (7): FakeNetwork, bssid, channel, encryption, hidden, rssi, ssid

### Community 172 - "FakeSoftAP"
Cohesion: 0.29
Nodes (5): FakeSoftAP, channel, hidden, password, ssid

### Community 173 - "Rtc"
Cohesion: 0.29
Nodes (6): Rtc, clockModes, hour, minute, second, writes

### Community 174 - "eslint.config.js"
Cohesion: 0.29
Nodes (6): frozenScripts, globals, js, path, siteApiGlobals, webInterfaceJsDir

### Community 177 - "FontHelper::Command::Crop"
Cohesion: 0.29
Nodes (3): FontHelper, FontHelper::Command, FontHelper::Command::Crop

### Community 178 - "placeholder"
Cohesion: 0.33
Nodes (6): type, placeholder, component, docker, parameters, steps

### Community 179 - "AttackType"
Cohesion: 0.33
Nodes (6): AttackType, active, maxPkts, packetCounter, tc, time

### Community 180 - "Device"
Cohesion: 0.33
Nodes (6): Device, apBssid, ch, mac, name, selected

### Community 184 - "FontHelper::Command::RemoveRange"
Cohesion: 0.33
Nodes (3): FontHelper, FontHelper::Command, FontHelper::Command::RemoveRange

### Community 185 - "WiFiMode_t"
Cohesion: 0.33
Nodes (5): WiFiMode_t, WIFI_AP, WIFI_AP_STA, WIFI_OFF, WIFI_STA

### Community 186 - "Page"
Cohesion: 0.33
Nodes (5): Page, content, type, uri, pages()

### Community 187 - "attack.spec.js"
Cohesion: 0.33
Nodes (4): fs, path, WEB_INTERFACE_DIR, installClock()

### Community 188 - "ssids.spec.js"
Cohesion: 0.33
Nodes (3): fs, path, WEB_INTERFACE_DIR

### Community 189 - "FontHelper::BitMap::Flipper"
Cohesion: 0.33
Nodes (3): FontHelper, FontHelper::BitMap, FontHelper::BitMap::Flipper

### Community 190 - "FontHelper::Command::FlipHorizontally"
Cohesion: 0.33
Nodes (3): FontHelper, FontHelper::Command, FontHelper::Command::FlipHorizontally

### Community 191 - "FontHelper::Command::FlipVertically"
Cohesion: 0.33
Nodes (3): FontHelper, FontHelper::Command, FontHelper::Command::FlipVertically

### Community 192 - "FontHelper::Command::Remove"
Cohesion: 0.33
Nodes (3): FontHelper, FontHelper::Command, FontHelper::Command::Remove

### Community 194 - "Development Tools"
Cohesion: 0.50
Nodes (5): Development Tools, oui.h Generated Vendor Table, Vendor List Updater, Generated Web Files (webfiles.h, data/web), Web Converter

### Community 197 - "SimpleListNode"
Cohesion: 0.50
Nodes (4): SimpleList<T>::getNode(), SimpleListNode, data, next

### Community 200 - "wifi_mode_t"
Cohesion: 0.50
Nodes (4): wifi_mode_t, ap, off, st

### Community 204 - "scripts"
Cohesion: 0.50
Nodes (4): scripts, coverage, lint, test

### Community 205 - "fail()"
Cohesion: 1.00
Nodes (3): fail(), help(), font_helper.sh script

### Community 208 - "AP"
Cohesion: 0.67
Nodes (3): AP, id, selected

## Knowledge Gaps
- **774 isolated node(s):** `id`, `selected`, `changed`, `list`, `running` (+769 more)
  These have ≤1 connection - possible missing edges or undocumented components. (Counts symbols only; 2209 node(s) total have ≤1 connection when file, concept and rationale nodes are included.)
- **91 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `DisplayUI` connect `Display UI Menus` to `Radio Fixture And Includes`, `SimpleButton Button`, `Display Test Fixture`, `DisplayUI Drawing`, `Clock Module`, `Display Button Tests`, `Screen Modes`, `Menu Nodes`, `Display Mode Setup`?**
  _High betweenness centrality (0.052) - this node is a cross-community bridge._
- **Are the 36 inferred relationships involving `TEST()` (e.g. with `appendFile()` and `b2a()`) actually correct?**
  _`TEST()` has 36 INFERRED edges - model-reasoned connections that need verification._
- **What connects `id`, `selected`, `changed` to the rest of the system?**
  _774 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `Settings Storage` be split into smaller, more focused modules?**
  _Cohesion score 0.03171717171717172 - nodes in this community are weakly interconnected._
- **Why does `Button` connect `SimpleButton Button` to `PS2 Gamepad`, `I2C Rotary Encoder`, `Display UI Menus`, `Rotary Encoder`, `Analog Stick`, `GPIO Expander Button`, `SPI Display And Pins`, `SimpleButton Events`, `SimpleButton Headers`, `Switch Input`, `Analog Button`?**
  _High betweenness centrality (0.049) - this node is a cross-community bridge._
- **Are the 24 inferred relationships involving `TEST_F()` (e.g. with `Attack` and `.deauthDevice()`) actually correct?**
  _`TEST_F()` has 24 INFERRED edges - model-reasoned connections that need verification._
- **Should `ArduinoJson Core Header` be split into smaller, more focused modules?**
  _Cohesion score 0.02913659449345095 - nodes in this community are weakly interconnected._