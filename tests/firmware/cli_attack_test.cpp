// The commands that drive the radio and the screen: scan, attack, send, stop,
// startap, stopap and screen. All SSIDs and MAC addresses are made up.
#include "cli_fixture.h"

namespace {

class CliScanTest : public CliTest {};
class CliAttackTest : public CliTest {
  protected:
    // Whether the deauth, beacon and probe attacks are active.
    static std::string activeModes() {
      const String json = attack.getStatusJSON();
      std::string active;
      int from = 0;

      for (const char* name : { "deauth ", "beacon ", "probe " }) {
        from = json.indexOf('[', from + 1);
        if (json.substring(from + 1, from + 5) == "true") active += name;
      }
      return active;
    }

    // Lets a second pass, and returns what the attack printed.
    std::string attackFor(uint32_t milliseconds) {
      currentTime += milliseconds;
      return output([] { attack.update(); });
    }
};
class CliSendTest : public CliTest {
  protected:
    static std::vector<uint8_t> bytesAt(const fake::Frame& frame, size_t from, size_t length) {
      return std::vector<uint8_t>(frame.bytes.begin() + from, frame.bytes.begin() + from + length);
    }
};
class CliApTest : public CliTest {
  protected:
    std::string status() {
      return output([] { wifi::printStatus(); });
    }
};

// ===== scan ===== //

TEST_F(CliScanTest, ScansEverythingByDefault) {
  EXPECT_TRUE(Contains(run("scan"), "Starting scan for access points"));
  EXPECT_EQ(scan.getMode(), String("AP+ST"));
  EXPECT_EQ(WiFi.scans.size(), 1u);
}

TEST_F(CliScanTest, ScansTheGivenTargets) {
  addAccesspoint("fake net", 1, 1);

  run("scan station");
  EXPECT_EQ(scan.getMode(), String("STs"));
  run("scan wifi");
  EXPECT_EQ(scan.getMode(), String("Sniffer"));
  run("scan ap");
  EXPECT_EQ(scan.getMode(), String("APs"));
  run("scan -a");
  EXPECT_EQ(scan.getMode(), String("AP+ST"));
}

TEST_F(CliScanTest, ReadsTheTimeInSecondsMinutesOrMilliseconds) {
  EXPECT_TRUE(Contains(run("scan wifi -t 5s"), "Starting packet sniffer - 5s"));
  EXPECT_TRUE(Contains(run("scan wifi time 2min"), "sniffer - 120s"));
  EXPECT_TRUE(Contains(run("scan wifi -t 3m"), "sniffer - 180s"));
  EXPECT_TRUE(Contains(run("scan wifi -t 7000"), "sniffer - 7s"));
  EXPECT_TRUE(Contains(run("scan wifi -t -4S"), "sniffer - 4s"));
  EXPECT_TRUE(Contains(run("scan wifi -t 0"), "sniffer -  infinitely"));
}

TEST_F(CliScanTest, ScansOnTheGivenChannel) {
  EXPECT_TRUE(Contains(run("scan wifi -ch 6"), "on channel 6\r\n"));
  EXPECT_EQ(wifi_channel, 6);
  EXPECT_EQ(fake::radio.channel, 6);
}

TEST_F(CliScanTest, HopsThroughAllChannels) {
  EXPECT_TRUE(Contains(run("scan wifi channel all"), "on channel 1 - 14"));
}

TEST_F(CliScanTest, RestartsAContinuousScan) {
  run("scan wifi -t 2s -c 7s");
  currentTime += 2001;

  EXPECT_TRUE(Contains(output([] { scan.update(); }), "restarting in 7"));
}

TEST_F(CliScanTest, ReportsAnUnknownParameterAndStillScans) {
  EXPECT_TRUE(Contains(run("scan bogus"), "Error Invalid parameter \"bogus\""));
  EXPECT_TRUE(scan.isScanning());
}

TEST_F(CliScanTest, ScansWithAMissingValue) {
  run("scan wifi -t");

  EXPECT_EQ(scan.getMode(), String("Sniffer"));
}

// ===== attack ===== //

TEST_F(CliAttackTest, StartsTheGivenAttacks) {
  EXPECT_TRUE(Contains(run("attack -d"), "Start attacking"));
  EXPECT_EQ(activeModes(), "deauth ");

  run("stop attack");
  run("attack beacon probe");
  EXPECT_EQ(activeModes(), "beacon probe ");

  run("stop attack");
  run("attack -da -b -p");
  EXPECT_EQ(activeModes(), "deauth beacon probe ");
}

TEST_F(CliAttackTest, ChangesTheAttacksWhileRunning) {
  GTEST_SKIP() << "Known bug #153";

  run("attack -d");
  run("attack -b");
  EXPECT_EQ(activeModes(), "beacon ");
}

TEST_F(CliAttackTest, WarnsWhenThereIsNoAttack) {
  EXPECT_TRUE(Contains(run("attack"), "WARNING: No valid attack mode set"));
  EXPECT_FALSE(attack.isRunning());
}

TEST_F(CliAttackTest, ReportsAnUnknownParameter) {
  EXPECT_TRUE(Contains(run("attack -b bogus"), "Error Invalid parameter \"bogus\""));
  EXPECT_TRUE(attack.isRunning());
}

TEST_F(CliAttackTest, PrintsItsStatusUnlessToldNotTo) {
  run("attack -b");
  EXPECT_TRUE(Contains(attackFor(1001), "[Pkt/s]"));

  run("attack -b -no");
  EXPECT_EQ(countOf(attackFor(1001), "[Pkt/s]"), 0u);
}

TEST_F(CliAttackTest, StopsAfterTheGivenTimeout) {
  run("attack -b -t 5s");
  attackFor(4000);
  EXPECT_TRUE(attack.isRunning());

  EXPECT_TRUE(Contains(attackFor(1001), "Timeout - "));
  EXPECT_FALSE(attack.isRunning());
}

TEST_F(CliAttackTest, StopsAfterTheTimeoutOfTheSettings) {
  attack_settings_t attackSettings = settings::getAttackSettings();

  attackSettings.timeout = 2;
  settings::setAttackSettings(attackSettings);

  run("attack -b");
  attackFor(1500);
  EXPECT_TRUE(attack.isRunning());

  attackFor(1001);
  EXPECT_FALSE(attack.isRunning());
}

TEST_F(CliAttackTest, PrintsTheStatus) {
  EXPECT_TRUE(Contains(run("attack status"), "[Pkt/s]"));
  EXPECT_FALSE(attack.isRunning());
}

TEST_F(CliAttackTest, TurnsTheStatusOutputOnAndOff) {
  run("attack -b -no");

  EXPECT_TRUE(Contains(run("attack status on"), "Enabled attack output"));
  EXPECT_TRUE(Contains(attackFor(1001), "[Pkt/s]"));
  EXPECT_TRUE(Contains(run("attack status off"), "Disabled attack output"));
  EXPECT_EQ(countOf(attackFor(1001), "[Pkt/s]"), 0u);
  EXPECT_TRUE(Contains(run("attack status bogus"), "Error Invalid parameter \"bogus\""));
}

// ===== stop ===== //

class CliStopTest : public CliTest {
  protected:
    void SetUp() override {
      CliTest::SetUp();
      writeText("/script.txt", "chicken\n");
      console->execFile("/script.txt");
      output([] {
        scan.start(SCAN_MODE_SNIFFER, 0, SCAN_MODE_OFF, 0, false, 1);
        attack.start(true, false, false, false, false, 0);
      });
    }

    bool queued() {
      output([] {
        scan.stop();
        attack.stop();
      });
      return !update().empty();
    }
};

TEST_F(CliStopTest, StopsEverything) {
  run("stop");

  EXPECT_FALSE(scan.isScanning());
  EXPECT_FALSE(attack.isRunning());
  EXPECT_FALSE(queued());
}

TEST_F(CliStopTest, StopsEverythingWithAll) {
  run("stop all");

  EXPECT_FALSE(scan.isScanning());
  EXPECT_FALSE(attack.isRunning());
  EXPECT_FALSE(queued());
}

TEST_F(CliStopTest, StopsOnlyTheScan) {
  run("stop scan");

  EXPECT_FALSE(scan.isScanning());
  EXPECT_TRUE(attack.isRunning());
  EXPECT_TRUE(queued());
}

TEST_F(CliStopTest, StopsOnlyTheAttack) {
  run("stop attack");

  EXPECT_TRUE(scan.isScanning());
  EXPECT_FALSE(attack.isRunning());
  EXPECT_TRUE(queued());
}

TEST_F(CliStopTest, StopsOnlyTheScript) {
  run("stop script");

  EXPECT_TRUE(scan.isScanning());
  EXPECT_TRUE(attack.isRunning());
  EXPECT_FALSE(queued());
}

TEST_F(CliStopTest, ReportsAnUnknownParameter) {
  EXPECT_TRUE(Contains(run("stop bogus"), "Error Invalid parameter \"bogus\""));
  EXPECT_TRUE(scan.isScanning());
  EXPECT_TRUE(attack.isRunning());
}

// ===== send ===== //

TEST_F(CliSendTest, DeauthenticatesAStation) {
  const std::string printed = run("send deauth 00:aa:bb:cc:dd:01 00:aa:bb:cc:dd:02 3 6");

  EXPECT_TRUE(Contains(printed, "Deauthing 00:aa:bb:cc:dd:01 -> 00:aa:bb:cc:dd:02"));
  ASSERT_EQ(fake::radio.frames.size(), 4u);
  EXPECT_EQ(fake::radio.frames[0].channel, 6);
  EXPECT_EQ(bytesAt(fake::radio.frames[0], 4, 6), macOf(2));
  EXPECT_EQ(bytesAt(fake::radio.frames[0], 10, 6), macOf(1));
  EXPECT_EQ(fake::radio.frames[0].bytes[24], 3);
}

TEST_F(CliSendTest, SendsABeacon) {
  EXPECT_TRUE(Contains(run("send beacon 00:aa:bb:cc:dd:01 fake 6"), "Sending Beacon \"fake\""));
  run("send beacon 00:aa:bb:cc:dd:01 fake 6 wpa2");

  ASSERT_EQ(fake::radio.frames.size(), 2u);
  EXPECT_EQ(fake::radio.frames[0].channel, 6);
  EXPECT_EQ(bytesAt(fake::radio.frames[0], 10, 6), macOf(1));
  EXPECT_EQ(fake::radio.frames[0].bytes[37], 32);  // padded to 32 characters
  EXPECT_EQ(bytesAt(fake::radio.frames[0], 38, 5), std::vector<uint8_t>({ 'f', 'a', 'k', 'e', ' ' }));
  EXPECT_GT(fake::radio.frames[1].bytes.size(), fake::radio.frames[0].bytes.size());
}

TEST_F(CliSendTest, SendsAProbeRequest) {
  EXPECT_TRUE(Contains(run("send probe 00:aa:bb:cc:dd:01 fake 6"), "Sending Probe \"fake\""));

  ASSERT_EQ(fake::radio.frames.size(), 1u);
  EXPECT_EQ(fake::radio.frames[0].channel, 6);
  EXPECT_EQ(bytesAt(fake::radio.frames[0], 10, 6), macOf(1));
  EXPECT_EQ(bytesAt(fake::radio.frames[0], 26, 5), std::vector<uint8_t>({ 'f', 'a', 'k', 'e', ' ' }));
}

TEST_F(CliSendTest, SendsACustomFrame) {
  EXPECT_TRUE(Contains(run("send custom c000a1ff"), "Sent out custom packet"));

  ASSERT_EQ(fake::radio.frames.size(), 1u);
  EXPECT_EQ(fake::radio.frames[0].bytes, std::vector<uint8_t>({ 0xc0, 0x00, 0xa1, 0xff }));
}

TEST_F(CliSendTest, ReportsACustomFrameThatFailed) {
  fake::radio.sendFails = [](size_t) { return true; };

  EXPECT_TRUE(Contains(run("send custom c000"), "Sending custom packet failed"));
}

TEST_F(CliSendTest, SendsNothingWithMissingOrExtraArguments) {
  for (const char* line : { "send", "send bogus", "send deauth 00:aa:bb:cc:dd:01 00:aa:bb:cc:dd:02 3",
                            "send deauth 00:aa:bb:cc:dd:01 00:aa:bb:cc:dd:02 3 6 7",
                            "send beacon 00:aa:bb:cc:dd:01 fake", "send probe 00:aa:bb:cc:dd:01 fake",
                            "send probe 00:aa:bb:cc:dd:01 fake 6 7" }) {
    EXPECT_TRUE(Contains(run(line), "not found :(")) << line;
  }

  EXPECT_TRUE(fake::radio.frames.empty());
}

TEST_F(CliSendTest, SendsNoDeauthFrameToAnInvalidAddress) {
  GTEST_SKIP() << "Known bug #154";

  EXPECT_TRUE(Contains(run("send deauth bogus 00:aa:bb:cc:dd:02 3 6"), "ERROR: MAC address invalid"));
  EXPECT_TRUE(fake::radio.frames.empty());
}

TEST_F(CliSendTest, SendsNoBeaconOrProbeFromAnInvalidAddress) {
  GTEST_SKIP() << "Known bug #154";

  run("send beacon bogus fake 6");
  run("send probe bogus fake 6");
  EXPECT_TRUE(fake::radio.frames.empty());
}

// ===== startap and stopap ===== //

TEST_F(CliApTest, StartsTheAccessPointWithTheSettings) {
  EXPECT_TRUE(Contains(run("startap"), "Started AP"));

  ASSERT_EQ(WiFi.softAPs.size(), 1u);
  EXPECT_EQ(WiFi.softAPs[0].ssid, String("pwned"));
  EXPECT_EQ(WiFi.softAPs[0].password, String("deauther"));
  EXPECT_EQ(WiFi.softAPs[0].channel, 1);
  EXPECT_FALSE(WiFi.softAPs[0].hidden);
  EXPECT_TRUE(Contains(status(), "Path: '/web'"));
}

TEST_F(CliApTest, StartsTheAccessPointWithTheGivenValues) {
  run("startap -p /mine -s \"fake net\" -pswd password123 -ch 6 -h");

  ASSERT_EQ(WiFi.softAPs.size(), 1u);
  EXPECT_EQ(WiFi.softAPs[0].ssid, String("fake net"));
  EXPECT_EQ(WiFi.softAPs[0].password, String("password123"));
  EXPECT_EQ(WiFi.softAPs[0].channel, 6);
  EXPECT_TRUE(WiFi.softAPs[0].hidden);
  EXPECT_TRUE(Contains(status(), "Path: '/mine'"));
}

TEST_F(CliApTest, AcceptsTheCaptivePortalOption) {
  const std::string printed = run("startap -cp");

  EXPECT_EQ(countOf(printed, "Invalid parameter"), 0u);
  EXPECT_TRUE(Contains(printed, "Started AP"));
}

TEST_F(CliApTest, EnablesTheCaptivePortal) {
  GTEST_SKIP() << "Known bug #151";

  run("startap -cp");
  EXPECT_TRUE(Contains(status(), "captive-portal: true"));
}

TEST_F(CliApTest, ReportsAnUnknownParameterAndStillStarts) {
  EXPECT_TRUE(Contains(run("startap bogus"), "Error Invalid parameter \"bogus\""));
  EXPECT_EQ(WiFi.softAPs.size(), 1u);
}

TEST_F(CliApTest, NamesTheInvalidParameter) {
  GTEST_SKIP() << "Known bug #155";

  EXPECT_TRUE(Contains(run("startap -h bogus"), "Error Invalid parameter \"bogus\""));
}

TEST_F(CliApTest, StopsTheAccessPoint) {
  run("startap");

  EXPECT_TRUE(Contains(run("stopap"), "Stopped Access Point"));
  EXPECT_EQ(WiFi.disconnects.size(), 1u);
}

// ===== screen ===== //

class CliScreenTest : public CliTest {};

TEST_F(CliScreenTest, ChangesTheMode) {
  EXPECT_TRUE(Contains(run("screen mode buttontest"), "Changed screen mode"));
  run("screen mode packetmonitor");
  run("screen -m loadingscreen");
  run("screen mode menu");

  EXPECT_EQ(fake::screen, std::vector<std::string>({
    fake::screenMode(DISPLAY_MODE::BUTTON_TEST), fake::screenMode(DISPLAY_MODE::PACKETMONITOR),
    fake::screenMode(DISPLAY_MODE::LOADSCAN), fake::screenMode(DISPLAY_MODE::MENU)
  }));
}

TEST_F(CliScreenTest, KeepsTheModeWhenItIsUnknownOrMissing) {
  EXPECT_TRUE(Contains(run("screen mode bogus"), "Error Invalid parameter \"bogus\""));
  EXPECT_TRUE(Contains(run("screen mode"), "Error Invalid parameter \"\""));
  EXPECT_TRUE(fake::screen.empty());
}

TEST_F(CliScreenTest, DoesNotReportAChangeForAnUnknownMode) {
  EXPECT_EQ(countOf(run("screen mode bogus"), "Changed screen mode"), 0u);
}

TEST_F(CliScreenTest, TurnsTheScreenOnAndOff) {
  run("screen on");
  run("screen off");

  EXPECT_EQ(fake::screen, std::vector<std::string>({ "on", "off" }));
}

TEST_F(CliScreenTest, ReportsAnIncompleteCommand) {
  EXPECT_TRUE(Contains(run("screen"), "not found :("));
  EXPECT_TRUE(Contains(run("screen bogus"), "not found :("));
  EXPECT_TRUE(fake::screen.empty());
}

}  // namespace
