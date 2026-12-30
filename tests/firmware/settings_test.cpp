// `settings` keeps global state, so every test starts from a cleared EEPROM, an
// empty filesystem and a saved reset(), and does not depend on test order.
#include <gtest/gtest.h>

#include <memory>

#include <EEPROM.h>
#include <LittleFS.h>
#include <littlefs_mock.h>

#include "settings.h"
#include "src/ArduinoJson-v5.13.5/ArduinoJson.h"

namespace {

const uint32_t MAGIC_NUM       = 3416245;
const char* const SETTINGS_FILE = "/settings.json";

class SettingsTest : public ::testing::Test {
  protected:
    void SetUp() override {
      fs.reset(new LittleFSMock(64 * 1024, 8 * 1024, 512));
      ASSERT_TRUE(LittleFS.begin());
      Serial.begin(115200);

      EEPROM.clear();
      settings::reset();
      settings::setAutosaveSettings({ true, 60 });
      settings::save(true);

      LittleFS.remove(SETTINGS_FILE);
      EEPROM.clear();
    }

    void TearDown() override {
      LittleFS.end();
      fs.reset();
    }

    std::unique_ptr<LittleFSMock> fs;
};

String readSettingsFile() {
  File file = LittleFS.open(SETTINGS_FILE, "r");

  if (!file) return String();

  String content = file.readString();

  file.close();
  return content;
}

settings_t storedSettings() {
  settings_t stored;

  EEPROM.get(SETTINGS_ADDR, stored);
  return stored;
}

// What a previous boot would have left in the EEPROM.
void store(const settings_t& stored) {
  EEPROM.put(SETTINGS_ADDR, stored);
}

void setMac(uint8_t* mac, uint8_t first) {
  for (uint8_t i = 0; i < 6; i++) mac[i] = first + i;
}

bool isZeroMac(const uint8_t* mac) {
  for (uint8_t i = 0; i < 6; i++) {
    if (mac[i] != 0) return false;
  }
  return true;
}

void setCredentials(const char* ssid, const char* password) {
  access_point_settings_t ap = settings::getAccessPointSettings();

  strncpy(ap.ssid, ssid, sizeof(ap.ssid) - 1);
  ap.ssid[sizeof(ap.ssid) - 1] = '\0';
  strncpy(ap.password, password, sizeof(ap.password) - 1);
  ap.password[sizeof(ap.password) - 1] = '\0';

  settings::setAccessPointSettings(ap);
}

String printSettings() {
  testing::internal::CaptureStdout();
  settings::print();
  Serial.flush();

  return String(testing::internal::GetCapturedStdout().c_str());
}

}  // namespace

// ===== load ===== //

TEST_F(SettingsTest, LoadWithAMatchingMagicNumberUsesTheStoredSettings) {
  settings_t stored = settings::getAllSettings();

  stored.attack.timeout = 1234;
  stored.wifi.channel   = 11;
  setMac(stored.wifi.mac_st, 0x10);
  setMac(stored.wifi.mac_ap, 0x20);
  store(stored);

  settings::load();

  EXPECT_EQ(settings::getAttackSettings().timeout, 1234u);
  EXPECT_EQ(settings::getWifiSettings().channel, 11);
  EXPECT_EQ(settings::getWifiSettings().mac_st[0], 0x10);
  EXPECT_EQ(settings::getWifiSettings().mac_ap[0], 0x20);
  EXPECT_EQ(EEPROM.commits(), 0u);
}

TEST_F(SettingsTest, LoadReplacesTheStoredVersionWithTheCompiledOne) {
  settings_t stored = settings::getAllSettings();

  stored.version = { 9, 9, 9 };
  store(stored);

  settings::load();

  EXPECT_EQ(settings::getVersion().major, DEAUTHER_VERSION_MAJOR);
  EXPECT_EQ(settings::getVersion().minor, DEAUTHER_VERSION_MINOR);
  EXPECT_EQ(settings::getVersion().revision, DEAUTHER_VERSION_REVISION);
}

TEST_F(SettingsTest, LoadWithAWrongMagicNumberResetsAndSaves) {
  settings_t stored = settings::getAllSettings();

  stored.magic_num      = MAGIC_NUM + 1;
  stored.attack.timeout = 1234;
  store(stored);

  settings::load();

  EXPECT_EQ(settings::getAttackSettings().timeout, static_cast<uint32_t>(ATTACK_TIMEOUT));
  EXPECT_EQ(EEPROM.commits(), 1u);
  EXPECT_EQ(storedSettings().magic_num, MAGIC_NUM);
  EXPECT_EQ(storedSettings().attack.timeout, static_cast<uint32_t>(ATTACK_TIMEOUT));
  EXPECT_TRUE(readSettingsFile().startsWith("{\"version\":"));
}

TEST_F(SettingsTest, LoadRegeneratesAllZeroMacAddressesForTheNextSave) {
  settings_t stored = settings::getAllSettings();

  memset(stored.wifi.mac_st, 0, 6);
  memset(stored.wifi.mac_ap, 0, 6);
  store(stored);

  settings::load();

  EXPECT_FALSE(isZeroMac(settings::getWifiSettings().mac_st));
  EXPECT_FALSE(isZeroMac(settings::getWifiSettings().mac_ap));

  settings::save();

  EXPECT_EQ(memcmp(storedSettings().wifi.mac_st, settings::getWifiSettings().mac_st, 6), 0);
  EXPECT_EQ(memcmp(storedSettings().wifi.mac_ap, settings::getWifiSettings().mac_ap, 6), 0);
}

// ===== reset ===== //

TEST_F(SettingsTest, ResetAppliesTheDefaults) {
  settings_t other;

  memset(&other, 0, sizeof(other));
  settings::setAllSettings(other);

  settings::reset();

  const settings_t& data = settings::getAllSettings();

  EXPECT_EQ(data.magic_num, MAGIC_NUM);
  EXPECT_EQ(data.version.major, DEAUTHER_VERSION_MAJOR);
  EXPECT_EQ(data.version.minor, DEAUTHER_VERSION_MINOR);
  EXPECT_EQ(data.version.revision, DEAUTHER_VERSION_REVISION);

  EXPECT_EQ(data.attack.attack_all_ch, ATTACK_ALL_CH);
  EXPECT_EQ(data.attack.random_tx, RANDOM_TX);
  EXPECT_EQ(data.attack.timeout, static_cast<uint32_t>(ATTACK_TIMEOUT));
  EXPECT_EQ(data.attack.deauths_per_target, DEAUTHS_PER_TARGET);
  EXPECT_EQ(data.attack.deauth_reason, DEAUTH_REASON);
  EXPECT_EQ(data.attack.beacon_interval, INTERVAL_100MS);
  EXPECT_EQ(data.attack.probe_frames_per_ssid, PROBE_FRAMES_PER_SSID);

  EXPECT_EQ(data.wifi.channel, 1);
  EXPECT_FALSE(isZeroMac(data.wifi.mac_st));
  EXPECT_FALSE(isZeroMac(data.wifi.mac_ap));

  EXPECT_EQ(data.sniffer.channel_time, CH_TIME);
  EXPECT_EQ(data.sniffer.min_deauth_frames, MIN_DEAUTH_FRAMES);

  const uint8_t ip[4] = AP_IP_ADDR;

  EXPECT_STREQ(data.ap.ssid, AP_SSID);
  EXPECT_STREQ(data.ap.password, AP_PASSWD);
  EXPECT_EQ(data.ap.hidden, AP_HIDDEN);
  EXPECT_EQ(memcmp(data.ap.ip, ip, 4), 0);

  EXPECT_EQ(data.web.enabled, WEB_ENABLED);
  EXPECT_EQ(data.web.captive_portal, WEB_CAPTIVE_PORTAL);
  EXPECT_EQ(data.web.use_spiffs, WEB_USE_SPIFFS);
  EXPECT_STREQ(data.web.lang, DEFAULT_LANG);

  EXPECT_EQ(data.cli.enabled, CLI_ENABLED);
  EXPECT_EQ(data.cli.serial_echo, CLI_ECHO);

  EXPECT_EQ(data.led.enabled, USE_LED);

  EXPECT_EQ(data.display.enabled, USE_DISPLAY);
  EXPECT_EQ(data.display.timeout, static_cast<uint32_t>(DISPLAY_TIMEOUT));
}

TEST_F(SettingsTest, ResetAppliesTheAutosaveDefaults) {
  GTEST_SKIP() << "Known bug #82";

  settings::setAutosaveSettings({ false, 0 });

  settings::reset();

  EXPECT_EQ(settings::getAutosaveSettings().enabled, AUTOSAVE_ENABLED);
  EXPECT_EQ(settings::getAutosaveSettings().time, static_cast<uint32_t>(AUTOSAVE_TIME));
}

TEST_F(SettingsTest, TheAutosaveIntervalDefaultIsInMilliseconds) {
  EXPECT_EQ(static_cast<uint32_t>(AUTOSAVE_TIME), 30000u);
}

// ===== save ===== //

TEST_F(SettingsTest, SaveWritesNothingWhenNothingChanged) {
  settings::save();

  EXPECT_EQ(EEPROM.commits(), 0u);
  EXPECT_FALSE(LittleFS.exists(SETTINGS_FILE));
}

TEST_F(SettingsTest, SaveWritesOnceAfterAChange) {
  settings::setLEDSettings({ true });

  settings::save();
  settings::save();

  EXPECT_EQ(EEPROM.commits(), 1u);
  EXPECT_TRUE(storedSettings().led.enabled);
  EXPECT_TRUE(LittleFS.exists(SETTINGS_FILE));
}

TEST_F(SettingsTest, SaveWritesWhenForced) {
  settings::save(true);

  EXPECT_EQ(EEPROM.commits(), 1u);
  EXPECT_EQ(storedSettings().magic_num, MAGIC_NUM);
  EXPECT_TRUE(LittleFS.exists(SETTINGS_FILE));
}

TEST_F(SettingsTest, SaveReportsAFileThatCannotBeWritten) {
  LittleFS.end();
  testing::internal::CaptureStdout();

  settings::save(true);
  Serial.flush();

  String output = testing::internal::GetCapturedStdout().c_str();

  EXPECT_GE(output.indexOf("ERROR: saving /settings.json"), 0);
  EXPECT_EQ(EEPROM.commits(), 1u);
}

TEST_F(SettingsTest, SaveWritesEverySettingToTheJsonFile) {
  wifi_settings_t wifi = settings::getWifiSettings();

  wifi.channel = 6;
  setMac(wifi.mac_st, 0x00);
  setMac(wifi.mac_ap, 0xa0);
  settings::setWifiSettings(wifi);

  settings::save();

  EXPECT_EQ(readSettingsFile(),
            "{\"version\":\"" DEAUTHER_VERSION "\","
            "\"autosave\":true,\"autosavetime\":60,"
            "\"beaconchannel\":false,\"randomTX\":false,\"attacktimeout\":600,"
            "\"deauthspertarget\":25,\"deauthReason\":1,\"beaconInterval\":false,\"probesPerSSID\":1,"
            "\"channel\":6,\"macSt\":\"00:01:02:03:04:05\",\"macAP\":\"a0:a1:a2:a3:a4:a5\","
            "\"chtime\":200,\"minDeauths\":3,"
            "\"ssid\":\"pwned\",\"password\":\"deauther\",\"hidden\":false,\"ip\":\"192.168.4.1\","
            "\"webinterface\":true,\"captivePortal\":false,\"webSpiffs\":false,\"lang\":\"en\","
            "\"serial\":true,\"serialEcho\":true,"
            "\"led\":false,"
            "\"display\":false,\"displayTimeout\":600}");
}

TEST_F(SettingsTest, SsidAndPasswordKeepTheirMaximumLengths) {
  const char* ssid     = "abcdefghijklmnopqrstuvwxyz012345";
  const char* password = "abcdefghijklmnopqrstuvwxyz012345ABCDEFGHIJKLMNOPQRSTUVWXYZ6789-_";

  ASSERT_EQ(strlen(ssid), 32u);
  ASSERT_EQ(strlen(password), 64u);
  setCredentials(ssid, password);

  settings::save();
  settings::reset();
  settings::load();

  EXPECT_STREQ(settings::getAccessPointSettings().ssid, ssid);
  EXPECT_STREQ(settings::getAccessPointSettings().password, password);
  EXPECT_GE(readSettingsFile().indexOf(String("\"ssid\":\"") + ssid + "\","), 0);
  EXPECT_GE(readSettingsFile().indexOf(String("\"password\":\"") + password + "\","), 0);
}

TEST_F(SettingsTest, AQuoteOrBackslashInTheCredentialsKeepsTheJsonValid) {
  GTEST_SKIP() << "Known bug #142";

  setCredentials("my \"ssid\"", "pass\\word");

  settings::save();

  String content = readSettingsFile();
  DynamicJsonBuffer buffer;
  JsonObject& json = buffer.parseObject(content);

  ASSERT_TRUE(json.success());
  EXPECT_STREQ(json["ssid"], "my \"ssid\"");
  EXPECT_STREQ(json["password"], "pass\\word");
}

// ===== print ===== //

TEST_F(SettingsTest, PrintShowsOneSettingPerLine) {
  String output = printSettings();

  EXPECT_GE(output.indexOf("[========== Settings ==========]\r\n"), 0);
  EXPECT_GE(output.indexOf("version: " DEAUTHER_VERSION "\r\n"), 0);
  EXPECT_GE(output.indexOf("autosavetime: 60\r\n"), 0);
  EXPECT_GE(output.indexOf("ssid: pwned\r\n"), 0);
  EXPECT_GE(output.indexOf("ip: 192.168.4.1\r\n"), 0);
  EXPECT_GE(output.indexOf("led: false\r\n"), 0);
  EXPECT_GE(output.indexOf("displayTimeout: 600\r\n"), 0);
  EXPECT_LT(output.indexOf('{'), 0);
  EXPECT_LT(output.indexOf('"'), 0);
}

TEST_F(SettingsTest, PrintShowsTheCredentialsAsTheyAreSet) {
  GTEST_SKIP() << "Known bug #143";

  setCredentials("a,b{c}", "pass,\"word\"");

  String output = printSettings();

  EXPECT_GE(output.indexOf("ssid: a,b{c}\r\n"), 0);
  EXPECT_GE(output.indexOf("password: pass,\"word\"\r\n"), 0);
}

// ===== getters and setters ===== //

TEST_F(SettingsTest, EverySetterIsReadBackByItsGetterAndMarksAChange) {
  settings::setAutosaveSettings({ false, 5 });
  EXPECT_FALSE(settings::getAutosaveSettings().enabled);
  EXPECT_EQ(settings::getAutosaveSettings().time, 5u);

  attack_settings_t attack = { true, true, 7, 8, 9, INTERVAL_1S, 10 };

  settings::setAttackSettings(attack);
  EXPECT_EQ(settings::getAttackSettings().timeout, 7u);
  EXPECT_EQ(settings::getAttackSettings().deauths_per_target, 8);
  EXPECT_EQ(settings::getAttackSettings().deauth_reason, 9);
  EXPECT_EQ(settings::getAttackSettings().beacon_interval, INTERVAL_1S);
  EXPECT_EQ(settings::getAttackSettings().probe_frames_per_ssid, 10);

  wifi_settings_t wifi = settings::getWifiSettings();

  wifi.channel = 13;
  settings::setWifiSettings(wifi);
  EXPECT_EQ(settings::getWifiSettings().channel, 13);

  settings::setSnifferSettings({ 300, 12 });
  EXPECT_EQ(settings::getSnifferSettings().channel_time, 300);
  EXPECT_EQ(settings::getSnifferSettings().min_deauth_frames, 12);

  setCredentials("network", "secret123");
  EXPECT_STREQ(settings::getAccessPointSettings().ssid, "network");
  EXPECT_STREQ(settings::getAccessPointSettings().password, "secret123");

  settings::setWebSettings({ false, true, true, "de" });
  EXPECT_FALSE(settings::getWebSettings().enabled);
  EXPECT_TRUE(settings::getWebSettings().captive_portal);
  EXPECT_TRUE(settings::getWebSettings().use_spiffs);
  EXPECT_STREQ(settings::getWebSettings().lang, "de");

  settings::setCLISettings({ false, false });
  EXPECT_FALSE(settings::getCLISettings().enabled);
  EXPECT_FALSE(settings::getCLISettings().serial_echo);

  settings::setLEDSettings({ true });
  EXPECT_TRUE(settings::getLEDSettings().enabled);

  settings::setDisplaySettings({ true, 42 });
  EXPECT_TRUE(settings::getDisplaySettings().enabled);
  EXPECT_EQ(settings::getDisplaySettings().timeout, 42u);
}

TEST_F(SettingsTest, EachSetterAloneMakesTheNextSaveWrite) {
  const std::vector<std::function<void()> > setters = {
    [] { settings::setAutosaveSettings(settings::getAutosaveSettings()); },
    [] { settings::setAttackSettings(settings::getAttackSettings()); },
    [] { settings::setWifiSettings(settings::getWifiSettings()); },
    [] { settings::setSnifferSettings(settings::getSnifferSettings()); },
    [] { settings::setAccessPointSettings(settings::getAccessPointSettings()); },
    [] { settings::setWebSettings(settings::getWebSettings()); },
    [] { settings::setCLISettings(settings::getCLISettings()); },
    [] { settings::setLEDSettings(settings::getLEDSettings()); },
    [] { settings::setDisplaySettings(settings::getDisplaySettings()); },
    [] {
      settings_t all = settings::getAllSettings();
      settings::setAllSettings(all);
    },
  };

  for (size_t i = 0; i < setters.size(); i++) {
    EEPROM.clear();

    setters[i]();
    settings::save();

    EXPECT_EQ(EEPROM.commits(), 1u) << "setter " << i;
  }
}

TEST_F(SettingsTest, SetAllSettingsKeepsTheCurrentVersion) {
  settings_t other = settings::getAllSettings();

  other.version       = { 9, 9, 9 };
  other.wifi.channel  = 9;

  settings::setAllSettings(other);

  EXPECT_EQ(settings::getWifiSettings().channel, 9);
  EXPECT_EQ(settings::getVersion().major, DEAUTHER_VERSION_MAJOR);
  EXPECT_EQ(settings::getVersion().minor, DEAUTHER_VERSION_MINOR);
  EXPECT_EQ(settings::getVersion().revision, DEAUTHER_VERSION_REVISION);
}
