// The get, set and reset commands. All SSIDs, passwords and MAC addresses are
// made up.
#include "cli_fixture.h"

namespace {

class CliSettingsTest : public CliTest {
  protected:
    // What `get <name>` prints after the echo of the command.
    std::string get(const char* name) {
      const std::string printed = run(String("get ") + name);

      return printed.substr(printed.find("\r\n") + 2);
    }
};

TEST_F(CliSettingsTest, GetsEverySetting) {
  const std::vector<std::pair<const char*, const char*>> defaults = {
    { "autosave", "true" },        { "autosavetime", "30000" },    { "beaconchannel", "0" },
    { "randomTX", "false" },       { "attacktimeout", "600" },   { "deauthspertarget", "25" },
    { "deauthReason", "1" },       { "beaconInterval", "true" }, { "probesPerSSID", "1" },
    { "channel", "1" },            { "chtime", "200" },          { "minDeauths", "3" },
    { "ssid", "pwned" },           { "password", "deauther" },   { "hidden", "false" },
    { "webinterface", "true" },    { "captivePortal", "false" }, { "webSpiffs", "false" },
    { "serial", "true" },          { "serialEcho", "true" },     { "led", "false" },
    { "display", "false" },        { "displayTimeout", "600" }
  };

  for (const auto& setting : defaults) {
    EXPECT_EQ(get(setting.first), std::string(setting.second) + "\r\n") << setting.first;
  }
}

TEST_F(CliSettingsTest, GetsTheVersionLanguageAndMacAddresses) {
  EXPECT_EQ(get("version"), std::string(DEAUTHER_VERSION) + "\r\n");
  EXPECT_TRUE(Contains(get("lang"), "en"));
  EXPECT_EQ(get("macSt"), std::string(macToStr(settings::getWifiSettings().mac_st).c_str()) + "\r\n");
  EXPECT_EQ(get("macAP"), std::string(macToStr(settings::getWifiSettings().mac_ap).c_str()) + "\r\n");
}

TEST_F(CliSettingsTest, GetsTheIpAddress) {
  EXPECT_EQ(get("ip"), "192.168.4.1\r\n");
}

TEST_F(CliSettingsTest, PrintsAllTheSettings) {
  EXPECT_TRUE(Contains(run("get settings"), "[========== Settings ==========]"));
}

TEST_F(CliSettingsTest, ReportsAnUnknownOrMissingSetting) {
  EXPECT_EQ(get("bogus"), "bogus setting not found\r\n");
  EXPECT_TRUE(Contains(run("get"), " setting not found"));
}

TEST_F(CliSettingsTest, SetsTheAutosaveAndAttackSettings) {
  for (const char* line : {
         "set autosave false", "set autosavetime 5", "set beaconchannel true", "set randomTX true",
         "set attacktimeout 30", "set deauthspertarget 7", "set deauthReason 4", "set beaconInterval false",
         "set probesPerSSID 2"
       }) {
    EXPECT_TRUE(Contains(run(line), "Set ")) << line;
  }

  EXPECT_FALSE(settings::getAutosaveSettings().enabled);
  EXPECT_EQ(settings::getAutosaveSettings().time, 5u);

  const attack_settings_t& attackSettings = settings::getAttackSettings();

  EXPECT_TRUE(attackSettings.attack_all_ch);
  EXPECT_TRUE(attackSettings.random_tx);
  EXPECT_EQ(attackSettings.timeout, 30u);
  EXPECT_EQ(attackSettings.deauths_per_target, 7);
  EXPECT_EQ(attackSettings.deauth_reason, 4);
  EXPECT_EQ(attackSettings.beacon_interval, INTERVAL_1S);
  EXPECT_EQ(attackSettings.probe_frames_per_ssid, 2);
}

TEST_F(CliSettingsTest, SetsTheWifiSnifferAndAccessPointSettings) {
  for (const char* line : {
         "set channel 9", "set macSt 00:aa:bb:cc:dd:01", "set macAP 00:aa:bb:cc:dd:02", "set chtime 300",
         "set minDeauths 4", "set ssid \"fake net\"", "set password password123", "set hidden true",
         "set ip 10.0.0.2"
       }) {
    EXPECT_TRUE(Contains(run(line), "Set ")) << line;
  }

  EXPECT_EQ(settings::getWifiSettings().channel, 9);
  EXPECT_EQ(macToStr(settings::getWifiSettings().mac_st), macText(1));
  EXPECT_EQ(macToStr(settings::getWifiSettings().mac_ap), macText(2));
  EXPECT_EQ(settings::getSnifferSettings().channel_time, 300);
  EXPECT_EQ(settings::getSnifferSettings().min_deauth_frames, 4);

  const access_point_settings_t& ap = settings::getAccessPointSettings();

  EXPECT_STREQ(ap.ssid, "fake net");
  EXPECT_STREQ(ap.password, "password123");
  EXPECT_TRUE(ap.hidden);
  EXPECT_EQ(std::vector<uint8_t>(ap.ip, ap.ip + 4), std::vector<uint8_t>({ 10, 0, 0, 2 }));
}

TEST_F(CliSettingsTest, SetsTheInterfaceSettings) {
  for (const char* line : {
         "set webinterface false", "set captivePortal true", "set webSpiffs true", "set lang de",
         "set serial false", "set led true", "set display true", "set displayTimeout 30", "set serialEcho false"
       }) {
    EXPECT_TRUE(Contains(run(line), "Set ")) << line;
  }

  EXPECT_FALSE(settings::getWebSettings().enabled);
  EXPECT_TRUE(settings::getWebSettings().captive_portal);
  EXPECT_TRUE(settings::getWebSettings().use_spiffs);
  EXPECT_STREQ(settings::getWebSettings().lang, "de");
  EXPECT_FALSE(settings::getCLISettings().enabled);
  EXPECT_FALSE(settings::getCLISettings().serial_echo);
  EXPECT_TRUE(settings::getLEDSettings().enabled);
  EXPECT_TRUE(settings::getDisplaySettings().enabled);
  EXPECT_EQ(settings::getDisplaySettings().timeout, 30u);
}

TEST_F(CliSettingsTest, ReportsWhatWasSet) {
  EXPECT_TRUE(Contains(run("set channel 9"), "Set channel = 9\r\n"));
}

TEST_F(CliSettingsTest, TakesANegativeNumberAsZero) {
  run("set attacktimeout -5");

  EXPECT_EQ(settings::getAttackSettings().timeout, 0u);
}

TEST_F(CliSettingsTest, SetReportsAnUnknownSetting) {
  const std::string printed = run("set bogus 1");

  EXPECT_TRUE(Contains(printed, "bogus not found"));
  EXPECT_EQ(countOf(printed, "Set "), 0u);
}

TEST_F(CliSettingsTest, SetNeedsOneValue) {
  EXPECT_TRUE(Contains(run("set channel"), "not found :("));
  EXPECT_TRUE(Contains(run("set channel 9 10"), "not found :("));
  EXPECT_EQ(settings::getWifiSettings().channel, 1);
}

TEST_F(CliSettingsTest, DoesNotReportAnInvalidAddressAsSet) {
  const std::string macSt = get("macSt");
  const std::string macAP = get("macAP");

  for (const char* line : { "set macSt bogus", "set macAP zz:zz:zz:zz:zz:zz" }) {
    const std::string printed = run(line);

    EXPECT_TRUE(Contains(printed, "ERROR: MAC address invalid")) << line;
    EXPECT_EQ(countOf(printed, "Set "), 0u) << line;
  }

  for (const char* value : { "999.1.1.1", "bogus", "1.2.3", "1.2.3.4.5" }) {
    const std::string printed = run(String("set ip ") + value);

    EXPECT_TRUE(Contains(printed, std::string("Invalid parameter \"") + value + "\"")) << value;
    EXPECT_EQ(countOf(printed, "Set "), 0u) << value;
  }

  EXPECT_EQ(get("macSt"), macSt);
  EXPECT_EQ(get("macAP"), macAP);
  EXPECT_EQ(get("ip"), "192.168.4.1\r\n");
}

TEST_F(CliSettingsTest, ResetsTheSettings) {
  run("set ssid changed");
  run("reset");

  EXPECT_STREQ(settings::getAccessPointSettings().ssid, "pwned");
}

}  // namespace
