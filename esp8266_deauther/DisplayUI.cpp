/* This software is licensed under the MIT License: https://github.com/spacehuhntech/esp8266_deauther */

#include "DisplayUI.h"
#include "led.h"

#include "settings.h"

// ===== adjustable ===== //
void DisplayUI::configInit() {
    // initialize display
    display.init();

    /*
       In case of a compiler (conversion char/uint8_t) error,
       make sure to have version 4 of the display library installed
       https://github.com/ThingPulse/esp8266-oled-ssd1306/releases/tag/4.0.0
     */
    display.setFont(DejaVu_Sans_Mono_12);

    display.setContrast(255);

    if (FLIP_DIPLAY) display.flipScreenVertically();

    display.clear();
    display.display();
}

void DisplayUI::configOn() {
    display.displayOn();
}

void DisplayUI::configOff() {
    display.displayOff();
}

void DisplayUI::updatePrefix() {
    display.clear();
}

void DisplayUI::updateSuffix() {
    display.display();
}

void DisplayUI::drawString(int x, int y, String str) {
    display.drawString(x, y, replaceUtf8(str, String(QUESTIONMARK)));
}

void DisplayUI::drawString(int row, String str) {
    drawString(0, row * lineHeight, str);
}

void DisplayUI::drawLine(int x1, int y1, int x2, int y2) {
    display.drawLine(x1, y1, x2, y2);
}

// ====================== //


DisplayUI::DisplayUI() {}

DisplayUI::~DisplayUI() {}


void DisplayUI::setup() {
    configInit();
    setupButtons();
    buttonTime = currentTime;

#ifdef RTC_DS3231
    bool h12;
    bool PM_time;
    clock.setClockMode(false);
    clockHour   = clock.getHour(h12, PM_time);
    clockMinute = clock.getMinute();
#else // ifdef RTC_DS3231
    clockHour   = random(12);
    clockMinute = random(60);
#endif // ifdef RTC_DS3231

    // ===== MENUS ===== //

    // MAIN MENU
    createMenu(&mainMenu, NULL, [this]() {
        addMenuNode(&mainMenu, D_SCAN, &scanMenu);          /// SCAN
        addMenuNode(&mainMenu, D_SHOW, &showMenu);          // SHOW
        addMenuNode(&mainMenu, D_ATTACK, &attackMenu);      // ATTACK
        addMenuNode(&mainMenu, D_PACKET_MONITOR, [this]() { // PACKET MONITOR
            scan.start(SCAN_MODE_SNIFFER, 0, SCAN_MODE_OFF, 0, false, wifi_channel);
            mode = DISPLAY_MODE::PACKETMONITOR;
        });
        addMenuNode(&mainMenu, D_CLOCK, &clockMenu); // CLOCK
        addMenuNode(&mainMenu, "STOPWATCH", &stopwatchMenu);
        addMenuNode(&mainMenu, "TIMER", &countdownMenu);
        addMenuNode(&mainMenu, "DEVICE STATUS", [this]() {
            mode = DISPLAY_MODE::STATUS;
            display.setFont(ArialMT_Plain_10);
            display.setTextAlignment(TEXT_ALIGN_LEFT);
        });
        addMenuNode(&mainMenu, "SETTINGS", &settingsMenu);
#if !defined(LED_DIGITAL) && (defined(LED_RGB) || defined(LED_NEOPIXEL) || defined(LED_DOTSTAR) || defined(LED_MY92))
        addMenuNode(&mainMenu, "RGB LED", &ledColorMenu);
#endif
#ifdef HIGHLIGHT_LED
        addMenuNode(&mainMenu, D_LED, [this]() {     // LED
            highlightLED = !highlightLED;
            digitalWrite(HIGHLIGHT_LED, highlightLED);
        });
#endif // ifdef HIGHLIGHT_LED
    });

    // SCAN MENU
    createMenu(&scanMenu, &mainMenu, [this]() {
        addMenuNode(&scanMenu, D_SCAN_APST, [this]() { // SCAN AP + ST
            scan.start(SCAN_MODE_ALL, 15000, SCAN_MODE_OFF, 0, true, wifi_channel);
            mode = DISPLAY_MODE::LOADSCAN;
        });
        addMenuNode(&scanMenu, D_SCAN_AP, [this]() { // SCAN AP
            scan.start(SCAN_MODE_APS, 0, SCAN_MODE_OFF, 0, true, wifi_channel);
            mode = DISPLAY_MODE::LOADSCAN;
        });
        addMenuNode(&scanMenu, D_SCAN_ST, [this]() { // SCAN ST
            scan.start(SCAN_MODE_STATIONS, 30000, SCAN_MODE_OFF, 0, true, wifi_channel);
            mode = DISPLAY_MODE::LOADSCAN;
        });
    });

    // SHOW MENU
    createMenu(&showMenu, &mainMenu, [this]() {
        addMenuNode(&showMenu, [this]() { // Accesspoints 0 [0]
            return leftRight(str(D_ACCESSPOINTS), (String)accesspoints.count(), maxLen - 1);
        }, &apListMenu);
        addMenuNode(&showMenu, [this]() { // Stations 0 [0]
            return leftRight(str(D_STATIONS), (String)stations.count(), maxLen - 1);
        }, &stationListMenu);
        addMenuNode(&showMenu, [this]() { // Names 0 [0]
            return leftRight(str(D_NAMES), (String)names.count(), maxLen - 1);
        }, &nameListMenu);
        addMenuNode(&showMenu, [this]() { // SSIDs 0
            return leftRight(str(D_SSIDS), (String)ssids.count(), maxLen - 1);
        }, &ssidListMenu);
    });

    // AP LIST MENU
    createMenu(&apListMenu, &showMenu, [this]() {
        // add APs to list
        int c = accesspoints.count();

        for (int i = 0; i < c; i++) {
            addMenuNode(&apListMenu, [i]() {
                return b2a(accesspoints.getSelected(i)) + accesspoints.getSSID(i);
            }, [this, i]() {
                accesspoints.getSelected(i) ? accesspoints.deselect(i) : accesspoints.select(i);
            }, [this, i]() {
                selectedID = i;
                changeMenu(&apMenu);
            });
        }
        addMenuNode(&apListMenu, D_SELECT_ALL, [this]() { // SELECT ALL
            accesspoints.selectAll();
            changeMenu(&apListMenu);
        });
        addMenuNode(&apListMenu, D_DESELECT_ALL, [this]() { // DESELECT ALL
            accesspoints.deselectAll();
            changeMenu(&apListMenu);
        });
        addMenuNode(&apListMenu, D_REMOVE_ALL, [this]() { // REMOVE ALL
            accesspoints.removeAll();
            goBack();
        });
    });

    // STATION LIST MENU
    createMenu(&stationListMenu, &showMenu, [this]() {
        // add stations to list
        int c = stations.count();

        for (int i = 0; i < c; i++) {
            addMenuNode(&stationListMenu, [i]() {
                return b2a(stations.getSelected(i)) +
                (stations.hasName(i) ? stations.getNameStr(i) : stations.getMacVendorStr(i));
            }, [this, i]() {
                stations.getSelected(i) ? stations.deselect(i) : stations.select(i);
            }, [this, i]() {
                selectedID = i;
                changeMenu(&stationMenu);
            });
        }

        addMenuNode(&stationListMenu, D_SELECT_ALL, [this]() { // SELECT ALL
            stations.selectAll();
            changeMenu(&stationListMenu);
        });
        addMenuNode(&stationListMenu, D_DESELECT_ALL, [this]() { // DESELECT ALL
            stations.deselectAll();
            changeMenu(&stationListMenu);
        });
        addMenuNode(&stationListMenu, D_REMOVE_ALL, [this]() { // REMOVE ALL
            stations.removeAll();
            goBack();
        });
    });

    // NAME LIST MENU
    createMenu(&nameListMenu, &showMenu, [this]() {
        // add device names to list
        int c = names.count();

        for (int i = 0; i < c; i++) {
            addMenuNode(&nameListMenu, [i]() {
                return names.getSelectedStr(i) + names.getName(i);
            }, [this, i]() {
                names.getSelected(i) ? names.deselect(i) : names.select(i);
            }, [this, i]() {
                selectedID = i;
                changeMenu(&nameMenu);
            });
        }
        addMenuNode(&nameListMenu, D_SELECT_ALL, [this]() { // SELECT ALL
            names.selectAll();
            changeMenu(&nameListMenu);
        });
        addMenuNode(&nameListMenu, D_DESELECT_ALL, [this]() { // DESELECT ALL
            names.deselectAll();
            changeMenu(&nameListMenu);
        });
        addMenuNode(&nameListMenu, D_REMOVE_ALL, [this]() { // REMOVE ALL
            names.removeAll();
            goBack();
        });
    });

    // SSID LIST MENU
    createMenu(&ssidListMenu, &showMenu, [this]() {
        addMenuNode(&ssidListMenu, D_CLONE_APS, [this]() { // CLONE APs
            ssids.cloneSelected(true);
            changeMenu(&ssidListMenu);
            ssids.save(false);
        });
        addMenuNode(&ssidListMenu, [this]() {
            return b2a(ssids.getRandom()) + str(D_RANDOM_MODE); // *RANDOM MODE
        }, [this]() {
            if (ssids.getRandom()) ssids.disableRandom();
            else ssids.enableRandom(10);
            changeMenu(&ssidListMenu);
        });

        // add ssids to list
        int c = ssids.count();

        for (int i = 0; i < c; i++) {
            addMenuNode(&ssidListMenu, [i]() {
                return ssids.getName(i).substring(0, ssids.getLen(i));
            }, [this, i]() {
                selectedID = i;
                changeMenu(&ssidMenu);
            }, [this, i]() {
                ssids.remove(i);
                changeMenu(&ssidListMenu);
                ssidListMenu.selected = i;
            });
        }

        addMenuNode(&ssidListMenu, D_REMOVE_ALL, [this]() { // REMOVE ALL
            ssids.removeAll();
            goBack();
        });
    });

    // AP MENU
    createMenu(&apMenu, &apListMenu, [this]() {
        addMenuNode(&apMenu, [this]() {
            return accesspoints.getSelectedStr(selectedID)  + accesspoints.getSSID(selectedID); // *<ssid>
        }, [this]() {
            accesspoints.getSelected(selectedID) ? accesspoints.deselect(selectedID) : accesspoints.select(selectedID);
        });
        addMenuNode(&apMenu, [this]() {
            return str(D_ENCRYPTION) + accesspoints.getEncStr(selectedID);
        }, NULL);                                                                          // Encryption: -/WPA2
        addMenuNode(&apMenu, [this]() {
            return str(D_RSSI) + (String)accesspoints.getRSSI(selectedID);
        }, NULL);                                                                          // RSSI: -90
        addMenuNode(&apMenu, [this]() {
            return str(D_CHANNEL) + (String)accesspoints.getCh(selectedID);
        }, NULL);                                                                          // Channel: 11
        addMenuNode(&apMenu, [this]() {
            return accesspoints.getMacStr(selectedID);
        }, NULL);                                                                          // 00:11:22:00:11:22
        addMenuNode(&apMenu, [this]() {
            return str(D_VENDOR) + accesspoints.getVendorStr(selectedID);
        }, NULL);                                                                          // Vendor: INTEL
        addMenuNode(&apMenu, [this]() {
            return accesspoints.getSelected(selectedID) ? str(D_DESELECT) : str(D_SELECT); // SELECT/DESELECT
        }, [this]() {
            accesspoints.getSelected(selectedID) ? accesspoints.deselect(selectedID) : accesspoints.select(selectedID);
        });
        addMenuNode(&apMenu, D_CLONE, [this]() { // CLONE
            ssids.add(accesspoints.getSSID(selectedID), accesspoints.getEnc(selectedID) != ENC_TYPE_NONE, 60, true);
            changeMenu(&showMenu);
            ssids.save(false);
        });
        addMenuNode(&apMenu, D_REMOVE, [this]() { // REMOVE
            accesspoints.remove(selectedID);
            apListMenu.list->remove(apListMenu.selected);
            goBack();
        });
    });

    // STATION MENU
    createMenu(&stationMenu, &stationListMenu, [this]() {
        addMenuNode(&stationMenu, [this]() {
            return stations.getSelectedStr(selectedID) +
            (stations.hasName(selectedID) ? stations.getNameStr(selectedID) : stations.getMacVendorStr(selectedID)); // <station
            // name>
        }, [this]() {
            stations.getSelected(selectedID) ? stations.deselect(selectedID) : stations.select(selectedID);
        });
        addMenuNode(&stationMenu, [this]() {
            return stations.getMacStr(selectedID);
        }, NULL);                                             // 00:11:22:00:11:22
        addMenuNode(&stationMenu, [this]() {
            return str(D_VENDOR) + stations.getVendorStr(selectedID);
        }, NULL);                                             // Vendor: INTEL
        addMenuNode(&stationMenu, [this]() {
            return str(D_AP) + stations.getAPStr(selectedID); // AP: someAP
        }, [this]() {
            int apID = accesspoints.find(stations.getAP(selectedID));

            if (apID >= 0) {
                selectedID = apID;
                changeMenu(&apMenu);
            }
        });
        addMenuNode(&stationMenu, [this]() {
            return str(D_PKTS) + String(*stations.getPkts(selectedID));
        }, NULL);                                                                      // Pkts: 12
        addMenuNode(&stationMenu, [this]() {
            return str(D_CHANNEL) + String(stations.getCh(selectedID));
        }, NULL);                                                                      // Channel: 11
        addMenuNode(&stationMenu, [this]() {
            return str(D_SEEN) + stations.getTimeStr(selectedID);
        }, NULL);                                                                      // Seen: <1min

        addMenuNode(&stationMenu, [this]() {
            return stations.getSelected(selectedID) ? str(D_DESELECT) : str(D_SELECT); // SELECT/DESELECT
        }, [this]() {
            stations.getSelected(selectedID) ? stations.deselect(selectedID) : stations.select(selectedID);
        });
        addMenuNode(&stationMenu, D_REMOVE, [this]() { // REMOVE
            stations.remove(selectedID);
            stationListMenu.list->remove(stationListMenu.selected);
            goBack();
        });
    });

    // NAME MENU
    createMenu(&nameMenu, &nameListMenu, [this]() {
        addMenuNode(&nameMenu, [this]() {
            return names.getSelectedStr(selectedID) + names.getName(selectedID); // <station name>
        }, [this]() {
            names.getSelected(selectedID) ? names.deselect(selectedID) : names.select(selectedID);
        });
        addMenuNode(&nameMenu, [this]() {
            return names.getMacStr(selectedID);
        }, NULL);                                                                   // 00:11:22:00:11:22
        addMenuNode(&nameMenu, [this]() {
            return str(D_VENDOR) + names.getVendorStr(selectedID);
        }, NULL);                                                                   // Vendor: INTEL
        addMenuNode(&nameMenu, [this]() {
            return str(D_AP) + names.getBssidStr(selectedID);
        }, NULL);                                                                   // AP: 00:11:22:00:11:22
        addMenuNode(&nameMenu, [this]() {
            return str(D_CHANNEL) + (String)names.getCh(selectedID);
        }, NULL);                                                                   // Channel: 11

        addMenuNode(&nameMenu, [this]() {
            return names.getSelected(selectedID) ? str(D_DESELECT) : str(D_SELECT); // SELECT/DESELECT
        }, [this]() {
            names.getSelected(selectedID) ? names.deselect(selectedID) : names.select(selectedID);
        });
        addMenuNode(&nameMenu, D_REMOVE, [this]() { // REMOVE
            names.remove(selectedID);
            nameListMenu.list->remove(nameListMenu.selected);
            goBack();
        });
    });

    // SSID MENU
    createMenu(&ssidMenu, &ssidListMenu, [this]() {
        addMenuNode(&ssidMenu, [this]() {
            return ssids.getName(selectedID).substring(0, ssids.getLen(selectedID));
        }, NULL);                                                   // SSID
        addMenuNode(&ssidMenu, [this]() {
            return str(D_ENCRYPTION) + ssids.getEncStr(selectedID); // WPA2
        }, [this]() {
            ssids.setWPA2(selectedID, !ssids.getWPA2(selectedID));
        });
        addMenuNode(&ssidMenu, D_REMOVE, [this]() { // REMOVE
            ssids.remove(selectedID);
            ssidListMenu.list->remove(ssidListMenu.selected);
            goBack();
        });
    });

    // ATTACK MENU
    createMenu(&attackMenu, &mainMenu, [this]() {
        addMenuNode(&attackMenu, [this]() { // *DEAUTH 0/0
            if (attack.isRunning()) return leftRight(b2a(deauthSelected) + str(D_DEAUTH),
                                                     (String)attack.getDeauthPkts() + SLASH +
                                                     (String)attack.getDeauthMaxPkts(), maxLen - 1);
            else return leftRight(b2a(deauthSelected) + str(D_DEAUTH), (String)scan.countSelected(), maxLen - 1);
        }, [this]() { // deauth
            deauthSelected = !deauthSelected;

            if (attack.isRunning()) {
                attack.start(beaconSelected, deauthSelected, false, probeSelected, true,
                             settings::getAttackSettings().timeout * 1000);
            }
        });
        addMenuNode(&attackMenu, [this]() { // *BEACON 0/0
            if (attack.isRunning()) return leftRight(b2a(beaconSelected) + str(D_BEACON),
                                                     (String)attack.getBeaconPkts() + SLASH +
                                                     (String)attack.getBeaconMaxPkts(), maxLen - 1);
            else return leftRight(b2a(beaconSelected) + str(D_BEACON), (String)ssids.count(), maxLen - 1);
        }, [this]() { // beacon
            beaconSelected = !beaconSelected;

            if (attack.isRunning()) {
                attack.start(beaconSelected, deauthSelected, false, probeSelected, true,
                             settings::getAttackSettings().timeout * 1000);
            }
        });
        addMenuNode(&attackMenu, [this]() { // *PROBE 0/0
            if (attack.isRunning()) return leftRight(b2a(probeSelected) + str(D_PROBE),
                                                     (String)attack.getProbePkts() + SLASH +
                                                     (String)attack.getProbeMaxPkts(), maxLen - 1);
            else return leftRight(b2a(probeSelected) + str(D_PROBE), (String)ssids.count(), maxLen - 1);
        }, [this]() { // probe
            probeSelected = !probeSelected;

            if (attack.isRunning()) {
                attack.start(beaconSelected, deauthSelected, false, probeSelected, true,
                             settings::getAttackSettings().timeout * 1000);
            }
        });
        addMenuNode(&attackMenu, [this]() { // START
            return leftRight(str(attack.isRunning() ? D_STOP_ATTACK : D_START_ATTACK),
                             attack.getPacketRate() > 0 ? (String)attack.getPacketRate() : String(), maxLen - 1);
        }, [this]() {
            if (attack.isRunning()) attack.stop();
            else attack.start(beaconSelected, deauthSelected, false, probeSelected, true,
                              settings::getAttackSettings().timeout * 1000);
        });
    });

    // CLOCK MENU
    createMenu(&clockMenu, &mainMenu, [this]() {
        addMenuNode(&clockMenu, D_CLOCK_DISPLAY, [this]() { // CLOCK
            mode = DISPLAY_MODE::CLOCK_DISPLAY;
            display.setFont(ArialMT_Plain_24);
            display.setTextAlignment(TEXT_ALIGN_CENTER);
        });
        addMenuNode(&clockMenu, D_CLOCK_SET, [this]() { // CLOCK SET TIME
            mode = DISPLAY_MODE::CLOCK;
            display.setFont(ArialMT_Plain_24);
            display.setTextAlignment(TEXT_ALIGN_CENTER);
        });
        addMenuNode(&clockMenu, [this]() {
            return String("FORMAT: ") + (clock24Hour ? "24H" : "12H");
        }, [this]() { clock24Hour = !clock24Hour; });
    });

    // STOPWATCH MENU
    createMenu(&stopwatchMenu, &mainMenu, [this]() {
        addMenuNode(&stopwatchMenu, "RESET", [this]() {
            stopwatchRunning = false;
            stopwatchElapsed = 0;
        });
        addMenuNode(&stopwatchMenu, "VIEW", [this]() {
            mode = DISPLAY_MODE::STOPWATCH;
            display.setFont(ArialMT_Plain_16);
            display.setTextAlignment(TEXT_ALIGN_CENTER);
        });
    });

    // TIMER
    createMenu(&countdownMenu, &mainMenu, [this]() {
        addMenuNode(&countdownMenu, [this]() {
            return String("MINUTES: ") + String(countdownMinutes);
        }, [this]() {
            countdownMinutes = countdownMinutes >= 60 ? 0 : countdownMinutes + 1;
        });
        addMenuNode(&countdownMenu, [this]() {
            return String("SECONDS: ") + String(countdownSeconds);
        }, [this]() {
            countdownSeconds = countdownSeconds >= 59 ? 0 : countdownSeconds + 1;
        });
        addMenuNode(&countdownMenu, "START TIMER", [this]() {
            stopCountdownLedAlert();
            countdownDuration = countdownMinutes * 60000UL + countdownSeconds * 1000UL;
            countdownRemaining = countdownDuration;
            countdownRunning = true;
            countdownFinished = false;
            countdownStartedAt = currentTime;
            countdownFlashOn = false;
            countdownSelection = 0;
            display.normalDisplay();
            mode = DISPLAY_MODE::COUNTDOWN;
            display.setFont(ArialMT_Plain_24);
            display.setTextAlignment(TEXT_ALIGN_CENTER);
        });
        addMenuNode(&countdownMenu, "RESET TIMER", &resetTimerMenu);
    });

    createMenu(&resetTimerMenu, &countdownMenu, [this]() {
        addMenuNode(&resetTimerMenu, "RESET MINUTES", [this]() {
            countdownMinutes = 0;
            countdownDuration = countdownMinutes * 60000UL + countdownSeconds * 1000UL;
            countdownRemaining = countdownDuration;
        });
        addMenuNode(&resetTimerMenu, "RESET SECONDS", [this]() {
            countdownSeconds = 0;
            countdownDuration = countdownMinutes * 60000UL + countdownSeconds * 1000UL;
            countdownRemaining = countdownDuration;
        });
    });

    // BUTTON AND DISPLAY SETTINGS
    createMenu(&settingsMenu, &mainMenu, [this]() {
        addMenuNode(&settingsMenu, [this]() {
            uint32_t seconds = settings::getDisplaySettings().timeout;
            return seconds == 0 ? String("TIMEOUT: OFF") :
                   String("TIMEOUT: ") + String(seconds / 60) + " MIN";
        }, [this]() {
            display_settings_t value = settings::getDisplaySettings();
            if (value.timeout == 0) value.timeout = 60;
            else if (value.timeout < 600) value.timeout += 60;
            else value.timeout = 0;
            settings::setDisplaySettings(value);
            settings::save();
        });
        addMenuNode(&settingsMenu, [this]() {
            return String("BRIGHTNESS: ") + String(brightnessStep * 10) + "%";
        }, [this]() {
            brightnessStep = brightnessStep <= 1 ? 10 : brightnessStep - 1;
            display.setContrast((uint16_t)brightnessStep * 255 / 10);
        });
        addMenuNode(&settingsMenu, [this]() {
            return String("SWAP UP/DOWN: ") + (swapNavigation ? "ON" : "OFF");
        }, [this]() { swapNavigation = !swapNavigation; });
    });

#if !defined(LED_DIGITAL) && (defined(LED_RGB) || defined(LED_NEOPIXEL) || defined(LED_DOTSTAR) || defined(LED_MY92))
    createMenu(&ledColorMenu, &mainMenu, [this]() {
        addMenuNode(&ledColorMenu, [this]() {
            return String("RED: ") + String(ledRedPercent) + "%";
        }, [this]() {
            ledRedPercent = (ledRedPercent + 10) % 110;
            led::setCustomColor(ledRedPercent * 255 / 100, ledGreenPercent * 255 / 100,
                                ledBluePercent * 255 / 100);
        });
        addMenuNode(&ledColorMenu, [this]() {
            return String("GREEN: ") + String(ledGreenPercent) + "%";
        }, [this]() {
            ledGreenPercent = (ledGreenPercent + 10) % 110;
            led::setCustomColor(ledRedPercent * 255 / 100, ledGreenPercent * 255 / 100,
                                ledBluePercent * 255 / 100);
        });
        addMenuNode(&ledColorMenu, [this]() {
            return String("BLUE: ") + String(ledBluePercent) + "%";
        }, [this]() {
            ledBluePercent = (ledBluePercent + 10) % 110;
            led::setCustomColor(ledRedPercent * 255 / 100, ledGreenPercent * 255 / 100,
                                ledBluePercent * 255 / 100);
        });
        addMenuNode(&ledColorMenu, "STATUS COLORS", []() {
            led::clearCustomColor();
        });
    });
#endif

    // ===================== //

    // set current menu to main menu
    changeMenu(&mainMenu);
    enabled   = true;
    startTime = currentTime;
}

#ifdef HIGHLIGHT_LED
void DisplayUI::setupLED() {
    pinMode(HIGHLIGHT_LED, OUTPUT);
    digitalWrite(HIGHLIGHT_LED, HIGH);
    highlightLED = true;
}

#endif // ifdef HIGHLIGHT_LED

void DisplayUI::update(bool force) {
    if (!enabled) return;

    up->update();
    down->update();
    a->update();
    b->update();

    draw(force);

    uint32_t timeout = settings::getDisplaySettings().timeout * 1000UL;
    if (timeout == 0) {
        if (tempOff && buttonTime == currentTime) on();
    } else if (!tempOff && currentTime - buttonTime >= timeout) {
        off();
    } else if (tempOff && currentTime - buttonTime < timeout) {
        on();
    }
}

void DisplayUI::on() {
    if (enabled) {
        configOn();
        tempOff    = false;
        buttonTime = currentTime; // update a button time to keep display on
        prntln(D_MSG_DISPLAY_ON);
    } else {
        prntln(D_ERROR_NOT_ENABLED);
    }
}

void DisplayUI::off() {
    if (enabled) {
        configOff();
        tempOff = true;
        prntln(D_MSG_DISPLAY_OFF);
    } else {
        prntln(D_ERROR_NOT_ENABLED);
    }
}

void DisplayUI::setupButtons() {
    up   = new ButtonPullup(BUTTON_UP);
    down = new ButtonPullup(BUTTON_DOWN);
    a    = new ButtonPullup(BUTTON_A);
    b    = new ButtonPullup(BUTTON_B);

    // === BUTTON UP === //
    up->setOnClicked([this]() {
        scrollCounter = 0;
        scrollTime    = currentTime;
        buttonTime    = currentTime;

        if (!tempOff) {
            if (mode == DISPLAY_MODE::MENU) {                 // when in menu, go up or down with cursor
                if (swapNavigation) {
                    if (currentMenu->selected < currentMenu->list->size() - 1) currentMenu->selected++;
                    else currentMenu->selected = 0;
                } else {
                    if (currentMenu->selected > 0) currentMenu->selected--;
                    else currentMenu->selected = currentMenu->list->size() - 1;
                }
            } else if (mode == DISPLAY_MODE::PACKETMONITOR) { // when in packet monitor, change channel
                scan.setChannel(wifi_channel + 1);
            } else if (mode == DISPLAY_MODE::CLOCK) {         // when in clock, change time
                setTime(clockHour, clockMinute + 1, clockSecond);
            } else if (mode == DISPLAY_MODE::STOPWATCH) {
                stopwatchSelection = 0;
            } else if (mode == DISPLAY_MODE::COUNTDOWN) {
                countdownSelection = 0;
            }
        }
    });

    up->setOnHolding([this]() {
        scrollCounter = 0;
        scrollTime    = currentTime;
        buttonTime    = currentTime;
        if (!tempOff) {
            if (mode == DISPLAY_MODE::MENU) {                 // when in menu, go up or down with cursor
                if (swapNavigation) {
                    if (currentMenu->selected < currentMenu->list->size() - 1) currentMenu->selected++;
                    else currentMenu->selected = 0;
                } else {
                    if (currentMenu->selected > 0) currentMenu->selected--;
                    else currentMenu->selected = currentMenu->list->size() - 1;
                }
            } else if (mode == DISPLAY_MODE::PACKETMONITOR) { // when in packet monitor, change channel
                scan.setChannel(wifi_channel + 1);
            } else if (mode == DISPLAY_MODE::CLOCK) {         // when in clock, change time
                setTime(clockHour + 1, clockMinute, clockSecond);
            } else if (mode == DISPLAY_MODE::STOPWATCH) {
                stopwatchSelection = 0;
            } else if (mode == DISPLAY_MODE::COUNTDOWN) {
                countdownSelection = 0;
            }
        }
    }, buttonDelay);

    // === BUTTON DOWN === //
    down->setOnClicked([this]() {
        scrollCounter = 0;
        scrollTime    = currentTime;
        buttonTime    = currentTime;
        if (!tempOff) {
            if (mode == DISPLAY_MODE::MENU) {                 // when in menu, go up or down with cursor
                if (swapNavigation) {
                    if (currentMenu->selected > 0) currentMenu->selected--;
                    else currentMenu->selected = currentMenu->list->size() - 1;
                } else {
                    if (currentMenu->selected < currentMenu->list->size() - 1) currentMenu->selected++;
                    else currentMenu->selected = 0;
                }
            } else if (mode == DISPLAY_MODE::PACKETMONITOR) { // when in packet monitor, change channel
                scan.setChannel(wifi_channel - 1);
            } else if (mode == DISPLAY_MODE::CLOCK) {         // when in clock, change time
                setTime(clockHour, clockMinute - 1, clockSecond);
            } else if (mode == DISPLAY_MODE::STOPWATCH) {
                stopwatchSelection = 1;
            } else if (mode == DISPLAY_MODE::COUNTDOWN) {
                countdownSelection = 1;
            }
        }
    });

    down->setOnHolding([this]() {
        scrollCounter = 0;
        scrollTime    = currentTime;
        buttonTime    = currentTime;
        if (!tempOff) {
            if (mode == DISPLAY_MODE::MENU) {                 // when in menu, go up or down with cursor
                if (swapNavigation) {
                    if (currentMenu->selected > 0) currentMenu->selected--;
                    else currentMenu->selected = currentMenu->list->size() - 1;
                } else {
                    if (currentMenu->selected < currentMenu->list->size() - 1) currentMenu->selected++;
                    else currentMenu->selected = 0;
                }
            } else if (mode == DISPLAY_MODE::PACKETMONITOR) { // when in packet monitor, change channel
                scan.setChannel(wifi_channel - 1);
            }

            else if (mode == DISPLAY_MODE::CLOCK) {           // when in clock, change time
                setTime(clockHour - 1, clockMinute, clockSecond);
            } else if (mode == DISPLAY_MODE::STOPWATCH) {
                stopwatchSelection = 1;
            } else if (mode == DISPLAY_MODE::COUNTDOWN) {
                countdownSelection = 1;
            }
        }
    }, buttonDelay);

    // === BUTTON A === //
    a->setOnClicked([this]() {
        scrollCounter = 0;
        scrollTime    = currentTime;
        buttonTime    = currentTime;
        if (!tempOff) {
            switch (mode) {
                case DISPLAY_MODE::MENU:

                    if (currentMenu->list->get(currentMenu->selected).click) {
                        currentMenu->list->get(currentMenu->selected).click();
                    }
                    break;

                case DISPLAY_MODE::PACKETMONITOR:
                case DISPLAY_MODE::LOADSCAN:
                    scan.stop();
                    mode = DISPLAY_MODE::MENU;
                    break;

                case DISPLAY_MODE::CLOCK_DISPLAY:
                    mode = DISPLAY_MODE::MENU;
                    display.setFont(DejaVu_Sans_Mono_12);
                    display.setTextAlignment(TEXT_ALIGN_LEFT);
                    break;

                case DISPLAY_MODE::CLOCK:
                    mode = DISPLAY_MODE::MENU;
                    display.setFont(DejaVu_Sans_Mono_12);
                    display.setTextAlignment(TEXT_ALIGN_LEFT);
                    break;

                case DISPLAY_MODE::STOPWATCH:
                    if (stopwatchSelection == 0) {
                        if (stopwatchRunning) {
                            stopwatchElapsed += currentTime - stopwatchStartedAt;
                            stopwatchRunning = false;
                        } else {
                            stopwatchStartedAt = currentTime;
                            stopwatchRunning = true;
                        }
                    } else {
                        mode = DISPLAY_MODE::MENU;
                        display.setFont(DejaVu_Sans_Mono_12);
                        display.setTextAlignment(TEXT_ALIGN_LEFT);
                    }
                    break;

                case DISPLAY_MODE::COUNTDOWN:
                    if (countdownSelection == 0) {
                        if (countdownFinished) {
                            stopCountdownLedAlert();
                            display.normalDisplay();
                            countdownFinished = false;
                            countdownFlashOn = false;
                            countdownRemaining = countdownDuration;
                        } else if (countdownRunning) {
                            uint32_t elapsed = currentTime - countdownStartedAt;
                            if (elapsed >= countdownRemaining) {
                                countdownRemaining = 0;
                                countdownRunning = false;
                                countdownFinished = true;
                                countdownFlashTime = currentTime;
                                countdownFlashOn = false;
                                startCountdownLedAlert();
                            } else {
                                countdownRemaining -= elapsed;
                                countdownRunning = false;
                            }
                        } else {
                            countdownStartedAt = currentTime;
                            countdownRunning = true;
                        }
                    } else {
                        countdownRunning = false;
                        countdownFinished = false;
                        countdownFlashOn = false;
                        stopCountdownLedAlert();
                        display.normalDisplay();
                        mode = DISPLAY_MODE::MENU;
                        display.setFont(DejaVu_Sans_Mono_12);
                        display.setTextAlignment(TEXT_ALIGN_LEFT);
                    }
                    break;

                case DISPLAY_MODE::STATUS:
                    mode = DISPLAY_MODE::MENU;
                    display.setFont(DejaVu_Sans_Mono_12);
                    display.setTextAlignment(TEXT_ALIGN_LEFT);
                    break;

                case DISPLAY_MODE::CREDITS:
                    mode = DISPLAY_MODE::MENU;
                    display.setFont(DejaVu_Sans_Mono_12);
                    display.setTextAlignment(TEXT_ALIGN_LEFT);
                    break;
            }
        }
    });

    a->setOnHolding([this]() {
        scrollCounter = 0;
        scrollTime    = currentTime;
        buttonTime    = currentTime;
        if (!tempOff) {
            if (mode == DISPLAY_MODE::MENU) {
                if (currentMenu->list->get(currentMenu->selected).hold) {
                    currentMenu->list->get(currentMenu->selected).hold();
                }
            }
        }
    }, 800);

    // === BUTTON B === //
    b->setOnClicked([this]() {
        scrollCounter = 0;
        scrollTime    = currentTime;
        buttonTime    = currentTime;
        if (!tempOff) {
            switch (mode) {
                case DISPLAY_MODE::MENU:
                    goBack();
                    break;

                case DISPLAY_MODE::PACKETMONITOR:
                case DISPLAY_MODE::LOADSCAN:
                    scan.stop();
                    mode = DISPLAY_MODE::MENU;
                    break;

                case DISPLAY_MODE::CLOCK:
                case DISPLAY_MODE::CLOCK_DISPLAY:
                    mode = DISPLAY_MODE::MENU;
                    display.setFont(DejaVu_Sans_Mono_12);
                    display.setTextAlignment(TEXT_ALIGN_LEFT);
                    break;

                case DISPLAY_MODE::STOPWATCH:
                    // B exits to the stopwatch submenu without clearing the time.
                    mode = DISPLAY_MODE::MENU;
                    display.setFont(DejaVu_Sans_Mono_12);
                    display.setTextAlignment(TEXT_ALIGN_LEFT);
                    break;

                case DISPLAY_MODE::COUNTDOWN:
                    countdownRunning = false;
                    countdownFinished = false;
                    countdownFlashOn = false;
                    stopCountdownLedAlert();
                    display.normalDisplay();
                    mode = DISPLAY_MODE::MENU;
                    display.setFont(DejaVu_Sans_Mono_12);
                    display.setTextAlignment(TEXT_ALIGN_LEFT);
                    break;

                case DISPLAY_MODE::STATUS:
                    mode = DISPLAY_MODE::MENU;
                    display.setFont(DejaVu_Sans_Mono_12);
                    display.setTextAlignment(TEXT_ALIGN_LEFT);
                    break;

                case DISPLAY_MODE::CREDITS:
                    mode = DISPLAY_MODE::MENU;
                    display.setFont(DejaVu_Sans_Mono_12);
                    display.setTextAlignment(TEXT_ALIGN_LEFT);
                    break;
            }
        }
    });
}

String DisplayUI::getChannel() {
    String ch = String(wifi_channel);

    if (ch.length() < 2) ch = ' ' + ch;
    return ch;
}

void DisplayUI::draw(bool force) {
    if (force || ((currentTime - drawTime > drawInterval) && currentMenu)) {
        drawTime = currentTime;

        updatePrefix();

#ifdef RTC_DS3231
        bool h12;
        bool PM_time;
        clockHour   = clock.getHour(h12, PM_time);
        clockMinute = clock.getMinute();
        clockSecond = clock.getSecond();
#else // ifdef RTC_DS3231
        if (currentTime - clockTime >= 1000) {
            setTime(clockHour, clockMinute, ++clockSecond);
            clockTime += 1000;
        }
#endif // ifdef RTC_DS3231

        if (countdownRunning) {
            uint32_t elapsed = currentTime - countdownStartedAt;
            if (elapsed >= countdownRemaining) {
                countdownRemaining = 0;
                countdownRunning = false;
                countdownFinished = true;
                countdownFlashTime = currentTime;
                countdownFlashOn = false;
                startCountdownLedAlert();
                display.normalDisplay();
            }
        }

        switch (mode) {
            case DISPLAY_MODE::BUTTON_TEST:
                drawButtonTest();
                break;

            case DISPLAY_MODE::MENU:
                drawMenu();
                break;

            case DISPLAY_MODE::CREDITS:
                drawCredits();
                break;

            case DISPLAY_MODE::LOADSCAN:
                drawLoadingScan();
                break;

            case DISPLAY_MODE::PACKETMONITOR:
                drawPacketMonitor();
                break;

            case DISPLAY_MODE::INTRO:
                if (!scan.isScanning() && (currentTime - startTime >= screenIntroTime)) {
                    mode = DISPLAY_MODE::MENU;
                }
                drawIntro();
                break;
            case DISPLAY_MODE::CLOCK:
            case DISPLAY_MODE::CLOCK_DISPLAY:
                drawClock();
                break;
            case DISPLAY_MODE::STOPWATCH:
                drawStopwatch();
                break;
            case DISPLAY_MODE::COUNTDOWN:
                drawCountdown();
                break;
            case DISPLAY_MODE::STATUS:
                drawStatus();
                break;
            case DISPLAY_MODE::RESETTING:
                drawResetting();
                break;
        }

        updateSuffix();
    }
}

void DisplayUI::drawButtonTest() {
    drawString(0, str(D_UP) + b2s(up->read()));
    drawString(1, str(D_DOWN) + b2s(down->read()));
    drawString(2, str(D_A) + b2s(a->read()));
    drawString(3, str(D_B) + b2s(b->read()));
}

void DisplayUI::drawMenu() {
    String tmp;
    int    tmpLen;
    int    row = (currentMenu->selected / 5) * 5;

    // correct selected if it's off
    if (currentMenu->selected < 0) currentMenu->selected = 0;
    else if (currentMenu->selected >= currentMenu->list->size()) currentMenu->selected = currentMenu->list->size() - 1;

    // draw menu entries
    for (int i = row; i < currentMenu->list->size() && i < row + 5; i++) {
        tmp    = currentMenu->list->get(i).getStr();
        tmpLen = tmp.length();

        // horizontal scrolling
        if ((currentMenu->selected == i) && (tmpLen >= maxLen)) {
            tmp = tmp + tmp;
            tmp = tmp.substring(scrollCounter, scrollCounter + maxLen - 1);

            if (((scrollCounter > 0) && (scrollTime < currentTime - scrollSpeed)) || ((scrollCounter == 0) && (scrollTime < currentTime - scrollSpeed * 4))) {
                scrollTime = currentTime;
                scrollCounter++;
            }

            if (scrollCounter > tmpLen) scrollCounter = 0;
        }

        tmp = (currentMenu->selected == i ? CURSOR : SPACE) + tmp;
        drawString(0, (i - row) * 12, tmp);
    }
}

void DisplayUI::drawIntro() {
    drawString(0, center(str(D_INTRO_0), maxLen));
    drawString(1, center(str(D_INTRO_1), maxLen));
    drawString(2, center(str(D_INTRO_2), maxLen));
    drawString(3, center(DEAUTHER_VERSION, maxLen));

    if (scan.isScanning()) {
        if (currentTime - startTime >= screenIntroTime + 4500) drawString(4, left(str(D_SCANNING_3), maxLen));
        else if (currentTime - startTime >= screenIntroTime + 3000) drawString(4, left(str(D_SCANNING_2), maxLen));
        else if (currentTime - startTime >= screenIntroTime + 1500) drawString(4, left(str(D_SCANNING_1), maxLen));
        else if (currentTime - startTime >= screenIntroTime) drawString(4, left(str(D_SCANNING_0), maxLen));
    }
}

void DisplayUI::drawCredits() {
    display.setFont(ArialMT_Plain_10);
    display.setTextAlignment(TEXT_ALIGN_CENTER);
    display.drawString(screenWidth / 2, 8, "Hardware by DSTIKE");
    display.drawString(screenWidth / 2, 26, "Software by execRooted");
    display.drawString(screenWidth / 2, 44, String("Version ") + DEAUTHER_VERSION);
}

void DisplayUI::drawLoadingScan() {
    String percentage;

    if (scan.isScanning()) {
        percentage = String(scan.getPercentage()) + '%';
    } else {
        percentage = str(DSP_SCAN_DONE);
    }

    drawString(0, leftRight(str(DSP_SCAN_FOR), scan.getMode(), maxLen));
    drawString(1, leftRight(str(DSP_APS), String(accesspoints.count()), maxLen));
    drawString(2, leftRight(str(DSP_STS), String(stations.count()), maxLen));
    drawString(3, leftRight(str(DSP_PKTS), String(scan.getPacketRate()) + str(DSP_S), maxLen));
    drawString(4, center(percentage, maxLen));
}

void DisplayUI::drawPacketMonitor() {
    double scale = scan.getScaleFactor(sreenHeight - lineHeight - 2);

    String headline = leftRight(str(D_CH) + getChannel() + String(' ') + String('[') + String(scan.deauths) + String(']'), String(scan.getPacketRate()) + str(D_PKTS), maxLen);

    drawString(0, 0, headline);

    if (scan.getMaxPacket() > 0) {
        int i = 0;
        int x = 0;
        int y = 0;

        while (i < SCAN_PACKET_LIST_SIZE && x < screenWidth) {
            y = (sreenHeight-1) - (scan.getPackets(i) * scale);
            i++;

            // Serial.printf("%d,%d -> %d,%d\n", x, (sreenHeight-1), x, y);
            drawLine(x, (sreenHeight-1), x, y);
            x++;

            // Serial.printf("%d,%d -> %d,%d\n", x, (sreenHeight-1), x, y);
            drawLine(x, (sreenHeight-1), x, y);
            x++;
        }
        // Serial.println("---------");
    }
}

void DisplayUI::drawClock() {
    int shownHour = clockHour;
    String suffix;
    if (!clock24Hour) {
        suffix = clockHour < 12 ? " AM" : " PM";
        shownHour = clockHour % 12;
        if (shownHour == 0) shownHour = 12;
    }

    String timeText = String(shownHour);
    timeText += ':';
    if (clockMinute < 10) timeText += '0';
    timeText += String(clockMinute);
    timeText += suffix;
    display.drawString(screenWidth / 2, 18, timeText);

}

void DisplayUI::drawStopwatch() {
    uint32_t elapsed = stopwatchElapsed;
    if (stopwatchRunning) elapsed += currentTime - stopwatchStartedAt;

    uint32_t centiseconds = (elapsed / 10) % 100;
    uint32_t seconds = (elapsed / 1000) % 60;
    uint32_t minutes = (elapsed / 60000) % 100;

    char text[12];
    snprintf(text, sizeof(text), "%02lu:%02lu.%02lu",
             (unsigned long)minutes,
             (unsigned long)seconds,
             (unsigned long)centiseconds);
    display.drawString(screenWidth / 2, 20, text);
    display.setFont(ArialMT_Plain_10);
    String action = stopwatchRunning ? "STOP" : "START";
    display.drawString(screenWidth / 2, 48,
                       String(stopwatchSelection == 0 ? ">" : "") + action +
                       (stopwatchSelection == 1 ? "  >MENU" : "   MENU"));
    display.setFont(ArialMT_Plain_16);
}

void DisplayUI::drawCountdown() {
    uint32_t remaining = countdownRemaining;
    if (countdownRunning) {
        uint32_t elapsed = currentTime - countdownStartedAt;
        remaining = elapsed >= countdownRemaining ? 0 : countdownRemaining - elapsed;
    }

    uint32_t minutes = remaining / 60000UL;
    uint32_t seconds = (remaining / 1000UL) % 60;
    char text[12];
    snprintf(text, sizeof(text), "%02lu:%02lu",
             (unsigned long)minutes, (unsigned long)seconds);
    display.drawString(screenWidth / 2, 18, text);

    if (countdownFinished) {
        if (currentTime - countdownFlashTime >= 500) {
            countdownFlashTime = currentTime;
            countdownFlashOn = !countdownFlashOn;
            if (countdownFlashOn) {
                display.invertDisplay();
                uint8_t red = ledRedPercent * 255 / 100;
                uint8_t green = ledGreenPercent * 255 / 100;
                uint8_t blue = ledBluePercent * 255 / 100;
                if (red == 0 && green == 0 && blue == 0) red = green = blue = 255;
                led::setAlertColor(red, green, blue, true);
#ifdef HIGHLIGHT_LED
                digitalWrite(HIGHLIGHT_LED, HIGH);
#endif // ifdef HIGHLIGHT_LED
            } else {
                display.normalDisplay();
                led::setAlertColor(0, 0, 0, false);
#ifdef HIGHLIGHT_LED
                digitalWrite(HIGHLIGHT_LED, LOW);
#endif // ifdef HIGHLIGHT_LED
            }
        }
        display.setFont(ArialMT_Plain_10);
        display.drawString(screenWidth / 2, 50,
                           countdownSelection == 0 ? ">RESET  MENU" : " RESET  >MENU");
        display.setFont(ArialMT_Plain_24);
    } else {
        display.setFont(ArialMT_Plain_10);
        String action = countdownRunning ? "STOP" : "START";
        display.drawString(screenWidth / 2, 50,
                           String(countdownSelection == 0 ? ">" : "") + action +
                           (countdownSelection == 1 ? "  >MENU" : "   MENU"));
        display.setFont(ArialMT_Plain_24);
    }
}

void DisplayUI::drawStatus() {
    uint32_t totalSeconds = currentTime / 1000UL;
    uint32_t days = totalSeconds / 86400UL;
    uint32_t hours = (totalSeconds / 3600UL) % 24;
    uint32_t minutes = (totalSeconds / 60UL) % 60;
    char uptime[22];
    snprintf(uptime, sizeof(uptime), "UPTIME: %02lud %02luh %02lum",
             (unsigned long)days, (unsigned long)hours, (unsigned long)minutes);
    drawString(0, uptime);
    drawString(1, String("HEAP: ") + String(ESP.getFreeHeap()));
    drawString(2, String("WIFI CH: ") + String(wifi_channel));
}

void DisplayUI::startCountdownLedAlert() {
    countdownLedAlertActive = true;
    countdownFlashOn = false;
    countdownFlashTime = currentTime;

    uint8_t red = ledRedPercent * 255 / 100;
    uint8_t green = ledGreenPercent * 255 / 100;
    uint8_t blue = ledBluePercent * 255 / 100;
    if (red == 0 && green == 0 && blue == 0) red = green = blue = 255;
    led::setAlertColor(red, green, blue, false);
#ifdef HIGHLIGHT_LED
    countdownSavedHighlightLED = highlightLED;
    digitalWrite(HIGHLIGHT_LED, LOW);
#endif // ifdef HIGHLIGHT_LED
    display.normalDisplay();
}

void DisplayUI::stopCountdownLedAlert() {
    if (countdownLedAlertActive) {
        countdownLedAlertActive = false;
        led::endAlert();
#ifdef HIGHLIGHT_LED
        digitalWrite(HIGHLIGHT_LED, countdownSavedHighlightLED ? HIGH : LOW);
#endif // ifdef HIGHLIGHT_LED
    }
    countdownFlashOn = false;
    display.normalDisplay();
}

void DisplayUI::drawResetting() {
    drawString(2, center(str(D_RESETTING), maxLen));
}

void DisplayUI::clearMenu(Menu* menu) {
    while (menu->list->size() > 0) {
        menu->list->remove(0);
    }
}

void DisplayUI::changeMenu(Menu* menu) {
    if (menu) {
        // only open list menu if it has nodes
        if (((menu == &apListMenu) && (accesspoints.count() == 0)) ||
            ((menu == &stationListMenu) && (stations.count() == 0)) ||
            ((menu == &nameListMenu) && (names.count() == 0))) {
            return;
        }

        bool restoreSelection = menu->selectionInitialized;
        uint8_t savedSelection = menu->selected;
        if (currentMenu) clearMenu(currentMenu);
        currentMenu = menu;
        currentMenu->selected = restoreSelection ? savedSelection : 0;
        buttonTime = currentTime;

        if (selectedID < 0) selectedID = 0;

        if (currentMenu->parentMenu) {
            addMenuNode(currentMenu, D_BACK, currentMenu->parentMenu); // add [BACK]
            if (!restoreSelection) currentMenu->selected = 1;
        }

        if (currentMenu->build) currentMenu->build();

        if (currentMenu->list->size() == 0) currentMenu->selected = 0;
        else if (currentMenu->selected >= currentMenu->list->size()) {
            currentMenu->selected = currentMenu->list->size() - 1;
        }
        currentMenu->selectionInitialized = true;
    }
}

void DisplayUI::goBack() {
    if (currentMenu->parentMenu) changeMenu(currentMenu->parentMenu);
}

void DisplayUI::createMenu(Menu* menu, Menu* parent, std::function<void()>build) {
    menu->list       = new SimpleList<MenuNode>;
    menu->parentMenu = parent;
    menu->selected   = 0;
    menu->selectionInitialized = false;
    menu->build      = build;
}

void DisplayUI::addMenuNode(Menu* menu, std::function<String()>getStr, std::function<void()>click,
                            std::function<void()>hold) {
    menu->list->add(MenuNode{ getStr, click, hold });
}

void DisplayUI::addMenuNode(Menu* menu, std::function<String()>getStr, std::function<void()>click) {
    addMenuNode(menu, getStr, click, NULL);
}

void DisplayUI::addMenuNode(Menu* menu, std::function<String()>getStr, Menu* next) {
    addMenuNode(menu, getStr, [this, next]() {
        changeMenu(next);
    });
}

void DisplayUI::addMenuNode(Menu* menu, const char* ptr, std::function<void()>click) {
    addMenuNode(menu, [ptr]() {
        return str(ptr);
    }, click);
}

void DisplayUI::addMenuNode(Menu* menu, const char* ptr, Menu* next) {
    addMenuNode(menu, [ptr]() {
        return str(ptr);
    }, next);
}

void DisplayUI::setTime(int h, int m, int s) {
    if (s >= 60) {
        s = 0;
        m++;
    }

    if (m >= 60) {
        m = 0;
        h++;
    }

    if (h >= 24) {
        h = 0;
    }

    if (s < 0) {
        s = 59;
        m--;
    }

    if (m < 0) {
        m = 59;
        h--;
    }

    if (h < 0) {
        h = 23;
    }

    clockHour   = h;
    clockMinute = m;
    clockSecond = s;

#ifdef RTC_DS3231
    clock.setHour(clockHour);
    clock.setMinute(clockMinute);
    clock.setSecond(clockSecond);
#endif // ifdef RTC_DS3231
}
