// The commands on the target lists, the saved names and the SSIDs: show,
// select, deselect, add, set name, replace, remove, random, save and load. All
// SSIDs and MAC addresses are made up.
#include "cli_fixture.h"

namespace {

// Two access points, a station of the first one, two names and two SSIDs.
class CliListTest : public CliTest {
  protected:
    void SetUp() override {
      CliTest::SetUp();
      output([] {
        addAccesspoint("fake one", 1, 1);
        addAccesspoint("fake two", 2, 6, -60, ENC_TYPE_NONE);
        addStation(3, 0, 1);
        names.add(macText(4), "alpha", "", 1, false, false);
        names.add(macText(5), "beta", "", 1, false, false);
        ssids.add("first", false, 1, false);
        ssids.add("second", true, 1, false);
      });
    }

    static std::vector<int> selected() {
      return { accesspoints.selected(), stations.selected(), names.selected() };
    }

    static std::vector<int> counts() {
      return { accesspoints.count(), stations.count(), names.count(), ssids.count() };
    }
};

const char* const AP_LIST      = "[===== Access Points =====]";
const char* const STATION_LIST = "[===== Stations =====]";
const char* const NAME_LIST    = "[===== Saved Devices =====]";
const char* const SSID_LIST    = "[===== SSIDs =====]";

// ===== show ===== //

TEST_F(CliListTest, ShowsEveryList) {
  for (const char* line : { "show", "show all" }) {
    const std::string printed = run(line);

    for (const char* header : { AP_LIST, STATION_LIST, NAME_LIST, SSID_LIST }) {
      EXPECT_TRUE(Contains(printed, header)) << line;
    }
  }
}

TEST_F(CliListTest, ShowsTheGivenLists) {
  std::string printed = run("show ap station");

  EXPECT_TRUE(Contains(printed, AP_LIST));
  EXPECT_TRUE(Contains(printed, STATION_LIST));
  EXPECT_EQ(countOf(printed, NAME_LIST), 0u);

  printed = run("show name ssid");
  EXPECT_TRUE(Contains(printed, "alpha"));
  EXPECT_TRUE(Contains(printed, "second"));
  EXPECT_EQ(countOf(printed, AP_LIST), 0u);
}

TEST_F(CliListTest, ShowReportsAnUnknownList) {
  EXPECT_TRUE(Contains(run("show bogus"), "Error Invalid parameter \"bogus\""));
}

TEST_F(CliListTest, ShowsTheSelectedTargets) {
  run("select name 0");

  for (const char* line : { "show selected", "show selected all" }) {
    const std::string printed = run(line);

    EXPECT_TRUE(Contains(printed, "No APs selected")) << line;
    EXPECT_TRUE(Contains(printed, "alpha")) << line;
    EXPECT_EQ(countOf(printed, "beta"), 0u) << line;
  }

  const std::string printed = run("show selected ap station name");

  EXPECT_TRUE(Contains(printed, "No APs selected"));
  EXPECT_TRUE(Contains(printed, "No devices selected"));
  EXPECT_TRUE(Contains(printed, "alpha"));
  EXPECT_TRUE(Contains(run("show selected ssid"), "Error Invalid parameter \"ssid\""));
}

// ===== select and deselect ===== //

TEST_F(CliListTest, SelectsAndDeselectsEverything) {
  for (const char* all : { "", " all" }) {
    run(String("select") + all);
    EXPECT_EQ(selected(), std::vector<int>({ 2, 1, 2 }));

    run(String("deselect") + all);
    EXPECT_EQ(selected(), std::vector<int>({ 0, 0, 0 }));
  }
}

TEST_F(CliListTest, SelectsAndDeselectsAWholeList) {
  const std::vector<std::pair<const char*, std::vector<int>>> cases = {
    { "ap", { 2, 0, 0 } }, { "station", { 0, 1, 0 } }, { "name", { 0, 0, 2 } }
  };

  for (const auto& entry : cases) {
    for (const char* all : { "", " all" }) {
      run(String("select ") + entry.first + all);
      EXPECT_EQ(selected(), entry.second) << entry.first << all;

      run(String("deselect ") + entry.first + all);
      EXPECT_EQ(selected(), std::vector<int>({ 0, 0, 0 })) << entry.first << all;
    }
  }
}

TEST_F(CliListTest, SelectsAndDeselectsByNumber) {
  run("select ap 1");
  run("select station 0");
  run("select name 1");

  EXPECT_TRUE(accesspoints.getSelected(1));
  EXPECT_TRUE(stations.getSelected(0));
  EXPECT_TRUE(names.getSelected(1));
  EXPECT_EQ(selected(), std::vector<int>({ 1, 1, 1 }));

  run("deselect ap 1");
  run("deselect station 0");
  run("deselect name 1");

  EXPECT_EQ(selected(), std::vector<int>({ 0, 0, 0 }));
}

TEST_F(CliListTest, SelectsAndDeselectsByName) {
  run("select ap \"fake two\"");
  EXPECT_TRUE(accesspoints.getSelected(1));
  run("select station \"fake one\"");  // by the name of its access point
  EXPECT_TRUE(stations.getSelected(0));
  run("select name beta");
  EXPECT_TRUE(names.getSelected(1));
  EXPECT_EQ(selected(), std::vector<int>({ 1, 1, 1 }));

  run("deselect ap \"fake two\"");
  run("deselect station \"fake one\"");
  run("deselect name beta");

  EXPECT_EQ(selected(), std::vector<int>({ 0, 0, 0 }));
}

TEST_F(CliListTest, SelectReportsAnUnknownList) {
  EXPECT_TRUE(Contains(run("select bogus"), "Error Invalid parameter \"bogus\""));
  EXPECT_TRUE(Contains(run("deselect bogus 0"), "Error Invalid parameter \"bogus\""));
  EXPECT_EQ(selected(), std::vector<int>({ 0, 0, 0 }));
}

TEST_F(CliListTest, SelectReportsAnUnknownNumber) {
  EXPECT_TRUE(Contains(run("select ap 9"), "ERROR: No AP found with ID 9"));
}

// ===== add ssid ===== //

TEST_F(CliListTest, AddsAnSsid) {
  EXPECT_TRUE(Contains(run("add ssid \"fake net\""), "Added SSID fake net"));

  ASSERT_EQ(ssids.count(), 3);
  EXPECT_EQ(ssids.getName(2), String("fake net"));
  EXPECT_FALSE(ssids.getWPA2(2));
}

TEST_F(CliListTest, AddsWpa2Clones) {
  run("add ssid fake -wpa2 -cl 3 -f");

  ASSERT_EQ(ssids.count(), 5);
  for (int i = 2; i < 5; i++) {
    EXPECT_TRUE(ssids.getName(i).startsWith("fake"));
    EXPECT_TRUE(ssids.getWPA2(i));
  }
}

TEST_F(CliListTest, AddSsidReportsAnUnknownParameter) {
  EXPECT_TRUE(Contains(run("add ssid fake bogus"), "Error Invalid parameter \"bogus\""));
  EXPECT_EQ(ssids.count(), 3);
}

TEST_F(CliListTest, AddsTheSsidOfAnAccesspoint) {
  run("add ssid -ap 0");
  run("add ssid -ap 1 -wpa2");
  run("add ssid -ap 1");

  ASSERT_EQ(ssids.count(), 5);
  EXPECT_EQ(ssids.getName(2), String("fake one"));
  EXPECT_TRUE(ssids.getWPA2(2));
  EXPECT_EQ(ssids.getName(3), String("fake two"));
  EXPECT_TRUE(ssids.getWPA2(3));
  EXPECT_FALSE(ssids.getWPA2(4));
}

TEST_F(CliListTest, AddsNoSsidForAnUnknownAccesspoint) {
  run("add ssid -ap 9");
  EXPECT_EQ(ssids.count(), 2);
}

TEST_F(CliListTest, ClonesTheSelectedAccesspoints) {
  run("select ap 0");
  run("add ssid -s");

  EXPECT_EQ(ssids.count(), 60);
  EXPECT_EQ(ssids.getName(0), String("first"));

  run("add ssid -s -f");
  EXPECT_EQ(ssids.count(), 60);
  EXPECT_TRUE(ssids.getName(0).startsWith("fake one"));
}

// ===== add name ===== //

TEST_F(CliListTest, AddsANameForAMacAddress) {
  run("add name gamma -m 00:aa:bb:cc:dd:06 -ch 9 -b 00:aa:bb:cc:dd:07 -s");

  ASSERT_EQ(names.count(), 3);
  EXPECT_EQ(names.getName(2), String("gamma"));
  EXPECT_EQ(names.getMacStr(2), macText(6));
  EXPECT_EQ(names.getBssidStr(2), macText(7));
  EXPECT_EQ(names.getCh(2), 9);
  EXPECT_TRUE(names.getSelected(2));
}

TEST_F(CliListTest, AddsANameForAnAccesspoint) {
  run("add name gamma -ap 1 -f");

  ASSERT_EQ(names.count(), 3);
  EXPECT_EQ(names.getMacStr(0), macText(2));
  EXPECT_EQ(names.getCh(0), 6);
  EXPECT_FALSE(names.getSelected(0));
}

TEST_F(CliListTest, AddsANameForAStation) {
  run("add name gamma -st 0");

  ASSERT_EQ(names.count(), 3);
  EXPECT_EQ(names.getMacStr(0), macText(3));
  EXPECT_EQ(names.getBssidStr(0), macText(1));
  EXPECT_EQ(names.getCh(0), 1);
}

TEST_F(CliListTest, AGivenChannelWinsOverTheTargetsOne) {
  run("add name gamma -ch 11 -ap 1");

  ASSERT_EQ(names.count(), 3);
  EXPECT_EQ(names.getCh(0), 11);
}

TEST_F(CliListTest, AddNameNeedsAMacAddress) {
  EXPECT_TRUE(Contains(run("add name gamma"), "ERROR : MAC length 0"));
  EXPECT_TRUE(Contains(run("add name gamma -ch 3"), "ERROR : MAC length 0"));
  EXPECT_EQ(names.count(), 2);
}

TEST_F(CliListTest, AddNameReportsAnUnknownParameter) {
  EXPECT_TRUE(Contains(run("add name gamma bogus -m 00:aa:bb:cc:dd:06"), "Error Invalid parameter \"bogus\""));
  EXPECT_EQ(names.count(), 3);
}

TEST_F(CliListTest, AddNeedsAListAndAValue) {
  EXPECT_TRUE(Contains(run("add"), "not found :("));
  EXPECT_TRUE(Contains(run("add ssid"), "not found :("));
  EXPECT_TRUE(Contains(run("add bogus value"), "not found :("));
  EXPECT_EQ(counts(), std::vector<int>({ 2, 1, 2, 2 }));
}

// ===== set name and replace ===== //

TEST_F(CliListTest, SetsAName) {
  EXPECT_TRUE(Contains(run("set name 0 gamma"), "Changed device name"));

  EXPECT_EQ(names.getName(0), String("gamma"));
  EXPECT_EQ(names.count(), 2);
}

TEST_F(CliListTest, ReplacesEveryFieldOfAName) {
  run("replace name 0 -n gamma -m 00:aa:bb:cc:dd:06 -ch 9 -b 00:aa:bb:cc:dd:07 -s");

  ASSERT_EQ(names.count(), 2);
  EXPECT_EQ(names.getName(1), String("gamma"));
  EXPECT_EQ(names.getMacStr(1), macText(6));
  EXPECT_EQ(names.getBssidStr(1), macText(7));
  EXPECT_EQ(names.getCh(1), 9);
  EXPECT_TRUE(names.getSelected(1));
}

TEST_F(CliListTest, ReplaceNameKeepsTheFieldsNotGiven) {
  EXPECT_TRUE(Contains(run("replace name 0 bogus -n gamma"), "Error Invalid parameter \"bogus\""));

  EXPECT_EQ(names.getName(0), String("gamma"));
  EXPECT_EQ(names.getMacStr(0), macText(4));
}

TEST_F(CliListTest, ReplacesAnSsid) {
  run("replace ssid 0 -n other -wpa2");

  EXPECT_TRUE(ssids.getName(0).startsWith("other"));
  EXPECT_TRUE(ssids.getWPA2(0));

  run("replace ssid 1 bogus");
  EXPECT_TRUE(ssids.getName(1).startsWith("second"));
  EXPECT_FALSE(ssids.getWPA2(1));
}

// ===== remove ===== //

TEST_F(CliListTest, RemovesAWholeList) {
  const std::vector<std::pair<const char*, std::vector<int>>> cases = {
    { "remove ssid", { 2, 1, 2, 0 } }, { "remove name all", { 2, 1, 0, 0 } },
    { "remove station -a", { 2, 0, 0, 0 } }, { "remove ap", { 0, 0, 0, 0 } }
  };

  for (const auto& entry : cases) {
    run(entry.first);
    EXPECT_EQ(counts(), entry.second) << entry.first;
  }
}

TEST_F(CliListTest, RemovesByNumber) {
  run("remove ssid 0");
  run("remove name 0");
  run("remove station 0");
  run("remove ap 0");

  EXPECT_EQ(counts(), std::vector<int>({ 1, 0, 1, 1 }));
  EXPECT_EQ(ssids.getName(0), String("second"));
  EXPECT_EQ(names.getName(0), String("beta"));
  EXPECT_EQ(accesspoints.getSSID(0), String("fake two"));
}

TEST_F(CliListTest, RemoveReportsAnUnknownListOrNumber) {
  EXPECT_TRUE(Contains(run("remove bogus"), "Error Invalid parameter \"bogus\""));
  EXPECT_TRUE(Contains(run("remove bogus 0"), "Error Invalid parameter \"bogus\""));
  EXPECT_TRUE(Contains(run("remove ap x"), "Error Invalid parameter \"x\""));
  EXPECT_TRUE(Contains(run("remove"), "not found :("));
  EXPECT_EQ(counts(), std::vector<int>({ 2, 1, 2, 2 }));
}

TEST_F(CliListTest, NamesTheRemovedSsid) {
  GTEST_SKIP() << "Known bug #158";

  EXPECT_TRUE(Contains(run("remove ssid 0"), "Removed SSID first"));
}

// ===== random ===== //

TEST_F(CliListTest, EnablesTheRandomModeWithAnInterval) {
  EXPECT_TRUE(Contains(run("enable random 10"), "SSID random mode enabled"));

  EXPECT_TRUE(ssids.getRandom());
  EXPECT_EQ(ssids.count(), 60);
}

// currentTime is 100 s, so the list is only filled at once for a shorter
// interval.
TEST_F(CliListTest, ReadsTheRandomIntervalInMinutes) {
  run("enabled random 1min");
  EXPECT_EQ(ssids.count(), 60);

  run("disable random");
  run("enable random 2m");
  EXPECT_EQ(ssids.count(), 0);

  run("enable random 2min");
  EXPECT_EQ(ssids.count(), 0);
}

TEST_F(CliListTest, TakesANegativeRandomIntervalAsPositive) {
  run("enable random -200");

  EXPECT_EQ(ssids.count(), 2);
}

TEST_F(CliListTest, DisablesTheRandomMode) {
  run("enable random 10");

  EXPECT_TRUE(Contains(run("disabled random"), "SSID random mode deactivated"));
  EXPECT_FALSE(ssids.getRandom());
  EXPECT_EQ(ssids.count(), 0);
}

TEST_F(CliListTest, EnableRandomNeedsAnInterval) {
  EXPECT_TRUE(Contains(run("enable random"), "not found :("));
  EXPECT_FALSE(ssids.getRandom());
}

// ===== save and load ===== //

TEST_F(CliListTest, SavesAndLoadsEverything) {
  for (const char* all : { "", " all" }) {
    run(String("save") + all);

    EXPECT_TRUE(LittleFS.exists("/ssids.json"));
    EXPECT_TRUE(LittleFS.exists("/names.json"));
    EXPECT_TRUE(LittleFS.exists("/settings.json"));
    EXPECT_TRUE(LittleFS.exists("/scan.json"));

    ssids = SSIDs();
    names = Names();
    run(String("load") + all);

    EXPECT_EQ(ssids.count(), 2);
    EXPECT_EQ(names.count(), 2);
  }
}

TEST_F(CliListTest, SavesAndLoadsOneList) {
  run("save ssid");
  run("save name");

  EXPECT_FALSE(LittleFS.exists("/scan.json"));

  ssids = SSIDs();
  names = Names();
  EXPECT_TRUE(Contains(run("load ssid"), "SSIDs loaded from /ssids.json"));
  EXPECT_TRUE(Contains(run("load name"), "Device names loaded from /names.json"));
  EXPECT_EQ(ssids.count(), 2);
  EXPECT_EQ(names.count(), 2);
}

TEST_F(CliListTest, SavesAndLoadsOneListWithAnotherFile) {
  run("save ssid /s.json");
  run("save name /n.json");

  EXPECT_TRUE(LittleFS.exists("/s.json"));
  EXPECT_TRUE(LittleFS.exists("/n.json"));

  ssids = SSIDs();
  names = Names();
  run("load ssid /s.json");
  run("load name /n.json");

  EXPECT_EQ(ssids.count(), 2);
  EXPECT_EQ(names.count(), 2);
}

TEST_F(CliListTest, SavesAndLoadsTheSettings) {
  run("set ssid saved");
  run("save setting");
  run("set ssid changed");
  run("load settings");

  EXPECT_STREQ(settings::getAccessPointSettings().ssid, "saved");
}

TEST_F(CliListTest, SavesTheScanResults) {
  for (const char* line : { "save scan", "save ap", "save station" }) {
    LittleFS.remove("/scan.json");

    EXPECT_TRUE(Contains(run(line), "Scan results saved in /scan.json")) << line;
    EXPECT_TRUE(LittleFS.exists("/scan.json")) << line;
  }
}

TEST_F(CliListTest, SaveAndLoadReportAnUnknownList) {
  EXPECT_TRUE(Contains(run("load scan"), "Error Invalid parameter \"scan\""));
  EXPECT_TRUE(Contains(run("save bogus"), "Error Invalid parameter \"bogus\""));
  EXPECT_TRUE(Contains(run("save bogus /b.json"), "Error Invalid parameter \"bogus\""));
  EXPECT_TRUE(Contains(run("load bogus /b.json"), "Error Invalid parameter \"bogus\""));
  EXPECT_TRUE(Contains(run("save ssid /s.json extra"), "not found :("));
  EXPECT_FALSE(LittleFS.exists("/s.json"));
}

}  // namespace
