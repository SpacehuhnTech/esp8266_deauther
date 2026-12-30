// DisplayUI's menus: their entries and what each entry does. They are reached
// with the buttons, and read from the frames of the fake display.
#include "display_fixture.h"

namespace {

using Texts = std::vector<std::string>;

// A row of the show menu: the count is aligned to the right of 17 characters.
std::string counted(const std::string& label, int count) {
  const std::string number = std::to_string(count);

  return label + std::string(17 - label.size() - number.size(), ' ') + number;
}

class DisplayMenuTest : public DisplayTest {
  protected:
    // Two access points, a station of the first one and a saved name.
    void addTargets() {
      apId = addAccesspoint("alpha", 1, 6);
      addAccesspoint("beta", 2, 11, -70, ENC_TYPE_NONE);
      addStation(5, apId, 6);
      names.add(macText(7), "gamma", macText(1), 6, false, false);
    }

    void openShow() {
      choose("SELECT");
    }

    void openList(const char* list) {
      openShow();
      choose(list);
    }

    uint8_t apId = 0;
};

// ===== main menu ===== //

TEST_F(DisplayMenuTest, SetupInitializesTheScreenAndShowsTheMainMenu) {
  EXPECT_EQ(1, fake::display.inits);
  EXPECT_EQ(1, fake::display.flips);
  EXPECT_EQ(255, fake::display.contrast);
  EXPECT_TRUE(hasMenuFont());
  EXPECT_EQ(DISPLAY_MODE::MENU, ui->getMode());
  EXPECT_EQ((Texts{ "|SCAN", " SELECT", " ATTACK", " PACKET MONITOR", " CLOCK" }), frame());
}

TEST_F(DisplayMenuTest, MainMenuListsItsEntries) {
#ifdef HIGHLIGHT_LED
  EXPECT_EQ((Texts{ "SCAN", "SELECT", "ATTACK", "PACKET MONITOR", "CLOCK", "LED" }), entries());
#else
  EXPECT_EQ((Texts{ "SCAN", "SELECT", "ATTACK", "PACKET MONITOR", "CLOCK" }), entries());
#endif
}

TEST_F(DisplayMenuTest, PacketMonitorStartsTheSnifferOnTheCurrentChannel) {
  wifi_channel = 6;

  choose("PACKET MONITOR");

  EXPECT_EQ(DISPLAY_MODE::PACKETMONITOR, ui->getMode());
  EXPECT_TRUE(scan.isSniffing());
  EXPECT_EQ(str(SC_MODE_SNIFFER), scan.getMode());
  EXPECT_FALSE(scan.hasTimeLimit());
  EXPECT_EQ(6, fake::radio.channel);
}

#ifdef HIGHLIGHT_LED
TEST_F(DisplayMenuTest, SetupLedTurnsTheHighlightLedOn) {
  pins::reset();

  ui->setupLED();

  EXPECT_TRUE(ui->highlightLED);
  EXPECT_EQ((std::vector<pins::Call>{ { pins::Function::PIN_MODE, HIGHLIGHT_LED, OUTPUT },
                                      { pins::Function::DIGITAL_WRITE, HIGHLIGHT_LED, HIGH } }),
            pins::calls());
}

TEST_F(DisplayMenuTest, LedEntryTogglesTheHighlightLed) {
  ui->setupLED();
  goTo("LED");
  pins::reset();

  click(BUTTON_A);
  click(BUTTON_A);

  EXPECT_TRUE(ui->highlightLED);
  EXPECT_EQ((std::vector<pins::Call>{ { pins::Function::DIGITAL_WRITE, HIGHLIGHT_LED, LOW },
                                      { pins::Function::DIGITAL_WRITE, HIGHLIGHT_LED, HIGH } }),
            pins::calls());
}
#endif

// ===== scan menu ===== //

TEST_F(DisplayMenuTest, ScanMenuListsTheScans) {
  choose("SCAN");

  EXPECT_EQ((Texts{ " [BACK]", "|SCAN AP + ST", " SCAN APs", " SCAN Stations" }), frame());
}

TEST_F(DisplayMenuTest, ScanApsAndStationsStartsAScanOfBoth) {
  choose("SCAN");
  choose("SCAN AP + ST");

  EXPECT_EQ(DISPLAY_MODE::LOADSCAN, ui->getMode());
  EXPECT_EQ(str(SC_MODE_ALL), scan.getMode());
  EXPECT_TRUE(scan.hasTimeLimit());
}

TEST_F(DisplayMenuTest, ScanApsStartsAScanWithoutTimeLimit) {
  choose("SCAN");
  choose("SCAN APs");

  EXPECT_EQ(DISPLAY_MODE::LOADSCAN, ui->getMode());
  EXPECT_EQ(str(SC_MODE_AP), scan.getMode());
  EXPECT_FALSE(scan.hasTimeLimit());
}

TEST_F(DisplayMenuTest, ScanStationsSniffsForThirtySeconds) {
  addAccesspoint("alpha", 1, 6);

  choose("SCAN");
  choose("SCAN Stations");

  EXPECT_EQ(DISPLAY_MODE::LOADSCAN, ui->getMode());
  EXPECT_EQ(str(SC_MODE_ST), scan.getMode());
  currentTime += 15000;
  EXPECT_EQ(50, scan.getPercentage());
}

// ===== show menu ===== //

TEST_F(DisplayMenuTest, ShowMenuCountsTheEmptyLists) {
  openShow();

  EXPECT_EQ((Texts{ " [BACK]", "|" + counted("APs ", 0), " " + counted("Stations ", 0), " " + counted("Names ", 0),
                    " " + counted("SSIDs ", 0) }),
            frame());
}

TEST_F(DisplayMenuTest, ShowMenuCountsTheFilledLists) {
  addTargets();
  ssids.add("delta", true, 1, false);

  openShow();

  EXPECT_EQ((Texts{ " [BACK]", "|" + counted("APs ", 2), " " + counted("Stations ", 1), " " + counted("Names ", 1),
                    " " + counted("SSIDs ", 1) }),
            frame());
}

TEST_F(DisplayMenuTest, EmptyTargetListsDoNotOpen) {
  openShow();

  for (const char* list : { "APs ", "Stations ", "Names " }) {
    choose(list);
    EXPECT_EQ(0u, cursor().rfind(list, 0)) << list;
  }
}

// ===== access points ===== //

TEST_F(DisplayMenuTest, AccessPointListShowsEveryAccessPoint) {
  addTargets();
  openList("APs ");

  EXPECT_EQ((Texts{ "[BACK]", " alpha", " beta", "SELECT ALL", "DESELECT ALL", "REMOVE ALL" }), entries());
}

TEST_F(DisplayMenuTest, ClickingAnAccessPointTogglesItsSelection) {
  addTargets();
  openList("APs ");

  click(BUTTON_A);
  EXPECT_TRUE(accesspoints.getSelected(0));
  EXPECT_EQ("*alpha", cursor());

  click(BUTTON_A);
  EXPECT_FALSE(accesspoints.getSelected(0));
  EXPECT_EQ(" alpha", cursor());
}

TEST_F(DisplayMenuTest, AccessPointListSelectsAndDeselectsAll) {
  addTargets();
  openList("APs ");

  choose("SELECT ALL");
  EXPECT_EQ(2, accesspoints.selected());
  EXPECT_EQ("*alpha", cursor());

  choose("DESELECT ALL");
  EXPECT_EQ(0, accesspoints.selected());
  EXPECT_EQ(" alpha", cursor());
}

TEST_F(DisplayMenuTest, RemovingAllAccessPointsGoesBackToTheShowMenu) {
  addTargets();
  openList("APs ");

  choose("REMOVE ALL");

  EXPECT_EQ(0, accesspoints.count());
  EXPECT_EQ(counted("APs ", 0), cursor());
}

TEST_F(DisplayMenuTest, AccessPointMenuShowsTheAccessPoint) {
  addTargets();
  openList("APs ");

  holdOn(" alpha");

  EXPECT_EQ((Texts{ "[BACK]", " alpha", "Encryption:WPA2", "RSSI:-50", "Channel:6", macText(1).c_str(), "Vendor:",
                    "SELECT", "CLONE SSID", "REMOVE" }),
            entries());
}

TEST_F(DisplayMenuTest, AccessPointMenuTogglesTheSelection) {
  addTargets();
  openList("APs ");
  holdOn(" alpha");

  click(BUTTON_A);
  EXPECT_TRUE(accesspoints.getSelected(0));
  EXPECT_EQ("*alpha", cursor());

  choose("DESELECT");
  EXPECT_FALSE(accesspoints.getSelected(0));
  EXPECT_EQ("SELECT", cursor());

  click(BUTTON_A);
  EXPECT_TRUE(accesspoints.getSelected(0));
}

TEST_F(DisplayMenuTest, AccessPointDetailsAreNotClickable) {
  addTargets();
  openList("APs ");
  holdOn(" alpha");

  choose("RSSI:");

  EXPECT_EQ("RSSI:-50", cursor());
}

TEST_F(DisplayMenuTest, CloningAnAccessPointSavesItsSsidAndGoesToTheShowMenu) {
  addTargets();
  openList("APs ");
  holdOn(" alpha");

  choose("CLONE SSID");

  ASSERT_EQ(60, ssids.count());
  EXPECT_EQ(0u, std::string(ssids.getName(0).c_str()).rfind("alpha", 0));
  EXPECT_TRUE(ssids.getWPA2(0));
  EXPECT_TRUE(LittleFS.exists("/ssids.json"));
  EXPECT_EQ(counted("APs ", 2), cursor());
}

TEST_F(DisplayMenuTest, RemovingAnAccessPointGoesBackToTheList) {
  addTargets();
  openList("APs ");
  holdOn(" alpha");

  choose("REMOVE");

  ASSERT_EQ(1, accesspoints.count());
  EXPECT_EQ((Texts{ " [BACK]", "| beta", " SELECT ALL", " DESELECT ALL", " REMOVE ALL" }), frame());
}

TEST_F(DisplayMenuTest, RemovingTheLastAccessPointLeavesItsMenu) {
  GTEST_SKIP() << "Known bug #162";

  addAccesspoint("alpha", 1, 6);
  openList("APs ");
  holdOn(" alpha");

  choose("REMOVE");

  ASSERT_EQ(0, accesspoints.count());
  EXPECT_EQ(counted("APs ", 0), cursor());
}

// ===== stations ===== //

TEST_F(DisplayMenuTest, StationListShowsTheNameOrTheVendorAndAddress) {
  addTargets();
  addStation(7, apId, 6);  // the address of the saved name
  openList("Stations ");

  EXPECT_EQ((Texts{ "[BACK]", " :cc:dd:05", " gamma", "SELECT ALL", "DESELECT ALL", "REMOVE ALL" }), entries());
}

TEST_F(DisplayMenuTest, ClickingAStationTogglesItsSelection) {
  addTargets();
  openList("Stations ");

  click(BUTTON_A);
  EXPECT_TRUE(stations.getSelected(0));
  EXPECT_EQ("*:cc:dd:05", cursor());

  click(BUTTON_A);
  EXPECT_FALSE(stations.getSelected(0));
}

TEST_F(DisplayMenuTest, StationListSelectsDeselectsAndRemovesAll) {
  addTargets();
  openList("Stations ");

  choose("SELECT ALL");
  EXPECT_EQ(1, stations.selected());

  choose("DESELECT ALL");
  EXPECT_EQ(0, stations.selected());

  choose("REMOVE ALL");
  EXPECT_EQ(0, stations.count());
  EXPECT_EQ(0u, cursor().rfind("APs ", 0));
}

TEST_F(DisplayMenuTest, StationMenuShowsTheStation) {
  addTargets();
  openList("Stations ");

  holdOn(" :cc");

  EXPECT_EQ((Texts{ "[BACK]", " :cc:dd:05", macText(5).c_str(), "Vendor:", "AP:alpha", "pkts1", "Channel:6",
                    "Seen:<1sec", "SELECT", "REMOVE" }),
            entries());
}

TEST_F(DisplayMenuTest, StationMenuTogglesTheSelection) {
  addTargets();
  openList("Stations ");
  holdOn(" :cc");

  click(BUTTON_A);
  EXPECT_TRUE(stations.getSelected(0));

  choose("DESELECT");
  EXPECT_FALSE(stations.getSelected(0));

  click(BUTTON_A);
  EXPECT_TRUE(stations.getSelected(0));
  EXPECT_EQ("DESELECT", cursor());
}

TEST_F(DisplayMenuTest, StationMenuOpensItsAccessPoint) {
  addTargets();
  openList("Stations ");
  holdOn(" :cc");

  choose("AP:alpha");

  EXPECT_EQ(" alpha", cursor());
  choose("[BACK]");
  EXPECT_EQ(" alpha", cursor());  // the access point list
  choose("[BACK]");
  EXPECT_EQ(counted("APs ", 2), cursor());
}

TEST_F(DisplayMenuTest, StationMenuStaysWhenTheAccessPointIsNotListed) {
  addStation(5, addNetwork("unlisted", 3, 6), 6);
  openList("Stations ");
  holdOn(" :cc");

  choose("AP:");

  EXPECT_EQ("AP:", cursor());
}

TEST_F(DisplayMenuTest, RemovingAStationGoesBackToTheList) {
  addTargets();
  addStation(7, apId, 6);
  openList("Stations ");
  holdOn(" :cc");

  choose("REMOVE");

  ASSERT_EQ(1, stations.count());
  EXPECT_EQ((Texts{ " [BACK]", "| gamma", " SELECT ALL", " DESELECT ALL", " REMOVE ALL" }), frame());
}

TEST_F(DisplayMenuTest, RemovingTheLastStationLeavesItsMenu) {
  // Run as written, the next frame dereferences a null pointer.
  GTEST_SKIP() << "Known bug #162";

  addTargets();
  openList("Stations ");
  holdOn(" :cc");

  choose("REMOVE");

  ASSERT_EQ(0, stations.count());
  EXPECT_EQ(0u, cursor().rfind("APs ", 0));
}

// ===== names ===== //

TEST_F(DisplayMenuTest, NameListShowsEveryName) {
  addTargets();
  openList("Names ");

  EXPECT_EQ((Texts{ "[BACK]", " gamma", "SELECT ALL", "DESELECT ALL", "REMOVE ALL" }), entries());
}

TEST_F(DisplayMenuTest, ClickingANameTogglesItsSelection) {
  addTargets();
  openList("Names ");

  click(BUTTON_A);
  EXPECT_TRUE(names.getSelected(0));
  EXPECT_EQ("*gamma", cursor());

  click(BUTTON_A);
  EXPECT_FALSE(names.getSelected(0));
}

TEST_F(DisplayMenuTest, NameListSelectsDeselectsAndRemovesAll) {
  addTargets();
  openList("Names ");

  choose("SELECT ALL");
  EXPECT_EQ(1, names.selected());

  choose("DESELECT ALL");
  EXPECT_EQ(0, names.selected());

  choose("REMOVE ALL");
  EXPECT_EQ(0, names.count());
  EXPECT_EQ(0u, cursor().rfind("APs ", 0));
}

TEST_F(DisplayMenuTest, NameMenuShowsTheName) {
  addTargets();
  openList("Names ");

  holdOn(" gamma");

  EXPECT_EQ((Texts{ "[BACK]", " gamma", macText(7).c_str(), "Vendor:", ("AP:" + macText(1)).substring(0, 17).c_str(),
                    "Channel:6", "SELECT", "REMOVE" }),
            entries());
}

TEST_F(DisplayMenuTest, NameMenuTogglesTheSelection) {
  addTargets();
  openList("Names ");
  holdOn(" gamma");

  click(BUTTON_A);
  EXPECT_TRUE(names.getSelected(0));

  choose("DESELECT");
  EXPECT_FALSE(names.getSelected(0));

  click(BUTTON_A);
  EXPECT_TRUE(names.getSelected(0));
}

TEST_F(DisplayMenuTest, RemovingANameGoesBackToTheList) {
  addTargets();
  names.add(macText(8), "epsilon", macText(1), 6, false, false);
  openList("Names ");
  holdOn(" gamma");

  choose("REMOVE");

  ASSERT_EQ(1, names.count());
  EXPECT_EQ((Texts{ " [BACK]", "| epsilon", " SELECT ALL", " DESELECT ALL", " REMOVE ALL" }), frame());
}

TEST_F(DisplayMenuTest, RemovingTheLastNameLeavesItsMenu) {
  GTEST_SKIP() << "Known bug #162";

  addTargets();
  openList("Names ");
  holdOn(" gamma");

  choose("REMOVE");

  ASSERT_EQ(0, names.count());
  EXPECT_EQ(0u, cursor().rfind("APs ", 0));
}

// ===== SSIDs ===== //

TEST_F(DisplayMenuTest, EmptySsidListOpens) {
  openList("SSIDs ");

  EXPECT_EQ((Texts{ " [BACK]", "|CLONE APs", "  RANDOM MODE", " REMOVE ALL" }), frame());
}

TEST_F(DisplayMenuTest, SsidListShowsEverySsid) {
  ssids.add("delta", true, 1, false);
  ssids.add("epsilon", false, 1, false);
  openList("SSIDs ");

  EXPECT_EQ((Texts{ "[BACK]", "CLONE APs", " RANDOM MODE", "delta", "epsilon", "REMOVE ALL" }), entries());
}

TEST_F(DisplayMenuTest, CloneApsSavesTheSelectedAccessPoints) {
  addAccesspoint("alpha", 1, 6);
  accesspoints.select(0);
  openList("SSIDs ");

  choose("CLONE APs");

  EXPECT_EQ(60, ssids.count());
  EXPECT_TRUE(LittleFS.exists("/ssids.json"));
}

TEST_F(DisplayMenuTest, RandomModeEntryTogglesRandomMode) {
  openList("SSIDs ");

  choose(" RANDOM MODE");
  EXPECT_TRUE(ssids.getRandom());
  goTo("*RANDOM MODE");

  click(BUTTON_A);
  EXPECT_FALSE(ssids.getRandom());
  EXPECT_EQ(0, ssids.count());
}

TEST_F(DisplayMenuTest, RemovingAllSsidsGoesBackToTheShowMenu) {
  ssids.add("delta", true, 1, false);
  openList("SSIDs ");

  choose("REMOVE ALL");

  EXPECT_EQ(0, ssids.count());
  EXPECT_EQ(0u, cursor().rfind("APs ", 0));
}

TEST_F(DisplayMenuTest, SsidMenuShowsTheSsid) {
  ssids.add("delta", true, 1, false);
  openList("SSIDs ");

  choose("delta");

  EXPECT_EQ((Texts{ " [BACK]", "|delta", " Encryption:WPA2", " REMOVE" }), frame());
}

TEST_F(DisplayMenuTest, SsidMenuTogglesWpa2) {
  ssids.add("delta", true, 1, false);
  openList("SSIDs ");
  choose("delta");

  choose("Encryption:");
  EXPECT_FALSE(ssids.getWPA2(0));
  EXPECT_EQ("Encryption:-", cursor());

  click(BUTTON_A);
  EXPECT_TRUE(ssids.getWPA2(0));
}

TEST_F(DisplayMenuTest, SsidMenuRemovesTheSsid) {
  ssids.add("delta", true, 1, false);
  ssids.add("epsilon", true, 1, false);
  openList("SSIDs ");
  choose("delta");

  choose("REMOVE");

  ASSERT_EQ(1, ssids.count());
  EXPECT_EQ((Texts{ " [BACK]", "|CLONE APs", "  RANDOM MODE", " epsilon", " REMOVE ALL" }), frame());
}

TEST_F(DisplayMenuTest, HoldingAnSsidRemovesIt) {
  ssids.add("delta", true, 1, false);
  ssids.add("epsilon", true, 1, false);
  openList("SSIDs ");

  holdOn("delta");

  ASSERT_EQ(1, ssids.count());
  EXPECT_EQ((Texts{ "[BACK]", "CLONE APs", " RANDOM MODE", "epsilon", "REMOVE ALL" }), entries());
}

TEST_F(DisplayMenuTest, CursorStaysInPlaceAfterHoldingAnSsidToRemoveIt) {
  GTEST_SKIP() << "Known bug #163";

  ssids.add("delta", true, 1, false);
  ssids.add("epsilon", true, 1, false);
  openList("SSIDs ");

  holdOn("delta");

  EXPECT_EQ("epsilon", cursor());
}

// ===== attack menu ===== //

TEST_F(DisplayMenuTest, AttackMenuShowsNothingSelectedAndAStoppedAttack) {
  choose("ATTACK");

  EXPECT_EQ((Texts{ " [BACK]", "|" + counted(" DEAUTH", 0), " " + counted(" BEACON", 0), " " + counted(" PROBE", 0),
                    " START            " }),
            frame());
}

TEST_F(DisplayMenuTest, AttackMenuCountsTheTargets) {
  addTargets();
  accesspoints.selectAll();
  ssids.add("delta", true, 1, false);

  choose("ATTACK");

  EXPECT_EQ((Texts{ " [BACK]", "|" + counted(" DEAUTH", 2), " " + counted(" BEACON", 1), " " + counted(" PROBE", 1),
                    " START            " }),
            frame());
}

TEST_F(DisplayMenuTest, AttackFlagsToggleWithoutStartingTheAttack) {
  choose("ATTACK");

  for (const char* mode : { " DEAUTH", " BEACON", " PROBE" }) {
    choose(mode);
    goTo("*" + std::string(mode + 1));
  }

  EXPECT_FALSE(attack.isRunning());
  choose("*PROBE");
  EXPECT_EQ(counted(" PROBE", 0), cursor());
}

TEST_F(DisplayMenuTest, StartAndStopRunTheSelectedAttack) {
  ssids.add("delta", true, 1, false);
  choose("ATTACK");
  choose(" BEACON");

  choose("START");
  ASSERT_TRUE(attack.isRunning());
  EXPECT_EQ(0u, cursor().rfind("STOP", 0));

  currentTime += 1001;
  attack.update();
  EXPECT_EQ(10u, attack.getBeaconMaxPkts());
  EXPECT_EQ(0u, attack.getProbeMaxPkts());

  click(BUTTON_A);
  EXPECT_FALSE(attack.isRunning());
}

TEST_F(DisplayMenuTest, StartWithNothingChosenDoesNotStart) {
  choose("ATTACK");

  choose("START");

  EXPECT_FALSE(attack.isRunning());
}

TEST_F(DisplayMenuTest, RunningAttackShowsItsPacketCounts) {
  ssids.add("delta", true, 1, false);
  choose("ATTACK");
  choose(" BEACON");
  choose("START");

  currentTime += 1001;
  attack.update();  // sets the packets per second
  currentTime += 500;
  attack.update();  // sends
  currentTime += 1001;
  attack.update();  // counts what was sent

  const std::string beacons = std::to_string(attack.getBeaconPkts()) + "/10";

  goTo("*BEACON");
  EXPECT_EQ("*BEACON" + std::string(17 - 7 - beacons.size(), ' ') + beacons, cursor());
  goTo(" DEAUTH");
  EXPECT_EQ(" DEAUTH       0/0", cursor());
  goTo(" PROBE");
  EXPECT_EQ(" PROBE        0/0", cursor());

  ASSERT_GT(attack.getPacketRate(), 0u);
  const std::string rate = std::to_string(attack.getPacketRate());

  goTo("STOP");
  EXPECT_EQ("STOP" + std::string(17 - 4 - rate.size(), ' ') + rate, cursor());
}

TEST_F(DisplayMenuTest, TogglingAModeRestartsARunningAttack) {
  ssids.add("delta", true, 1, false);
  choose("ATTACK");
  choose(" BEACON");
  choose("START");

  for (const char* mode : { " DEAUTH", " PROBE", "*BEACON" }) {
    choose(mode);
    EXPECT_TRUE(attack.isRunning()) << mode;
  }

  choose("*DEAUTH");
  choose("*PROBE");
  EXPECT_FALSE(attack.isRunning());  // nothing left to run
}

TEST_F(DisplayMenuTest, ARestartedAttackRunsTheChosenModes) {
  GTEST_SKIP() << "Known bug #153";

  ssids.add("delta", true, 1, false);
  choose("ATTACK");
  choose(" BEACON");
  choose("START");

  choose(" PROBE");
  currentTime += 1001;
  attack.update();

  EXPECT_EQ(10u, attack.getBeaconMaxPkts());
  EXPECT_EQ(1u, attack.getProbeMaxPkts());
}

// ===== clock menu ===== //

TEST_F(DisplayMenuTest, ClockMenuListsTheClocks) {
  choose("CLOCK");

  EXPECT_EQ((Texts{ "[BACK]", "PREDATOR CLOCK", "CRYPTIC CLOCK", "RANDOM CLOCK", "CLOCK DISPLAY", "SET CLOCK" }),
            entries());
}

struct ClockEntry {
  const char* entry;
  DISPLAY_MODE mode;
  const uint8_t* font;  // compared by content
  size_t size;
};

TEST_F(DisplayMenuTest, ClockEntriesShowTheirClock) {
  const ClockEntry clocks[] = {
    { "PREDATOR CLOCK", DISPLAY_MODE::CLOCK_DISPLAY, Predator_Plain_24, sizeof(Predator_Plain_24) },
    { "CRYPTIC CLOCK", DISPLAY_MODE::CLOCK_DISPLAY, Cryptic_Plain_36, sizeof(Cryptic_Plain_36) },
    { "RANDOM CLOCK", DISPLAY_MODE::CLOCK_DISPLAY, Random_Plain_24, sizeof(Random_Plain_24) },
    { "CLOCK DISPLAY", DISPLAY_MODE::CLOCK_DISPLAY, ArialMT_Plain_24, sizeof(ArialMT_Plain_24) },
    { "SET CLOCK", DISPLAY_MODE::CLOCK, ArialMT_Plain_24, sizeof(ArialMT_Plain_24) },
  };

  for (const ClockEntry& clock : clocks) {
    SCOPED_TRACE(clock.entry);
    ui->setMode(DISPLAY_MODE::MENU);
    if (std::string(clock.entry) == "PREDATOR CLOCK") choose("CLOCK");
    choose(clock.entry);

    EXPECT_EQ(clock.mode, ui->getMode());
    EXPECT_EQ(0, memcmp(ui->clockApp.font, clock.font, clock.size));
    EXPECT_EQ(ui->clockApp.font, fake::display.font);
    EXPECT_EQ(TEXT_ALIGN_CENTER, fake::display.alignment);
  }
}

}  // namespace
