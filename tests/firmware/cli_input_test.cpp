// The command line's input: the serial port, the script queue and the delay,
// and how a line is split into commands and arguments. All SSIDs and MAC
// addresses are made up.
#include "cli_fixture.h"

namespace {

class CliInputTest : public CliTest {
  protected:
    void disableEcho() {
      cli_settings_t cliSettings = settings::getCLISettings();

      cliSettings.serial_echo = false;
      settings::setCLISettings(cliSettings);
    }
};

// ===== serial input and queue ===== //

TEST_F(CliInputTest, RunsALineFromTheSerialInput) {
  type("chicken\n");

  EXPECT_TRUE(Contains(update(), "# chicken"));
}

TEST_F(CliInputTest, RunsOneLinePerUpdate) {
  type("chicken\ninfo\n");

  const std::string first = update();

  EXPECT_TRUE(Contains(first, "# chicken"));
  EXPECT_EQ(countOf(first, "# info"), 0u);
  EXPECT_TRUE(Contains(update(), "# info"));
}

TEST_F(CliInputTest, IgnoresAnEmptyLine) {
  type("\n");

  EXPECT_EQ(update(), "");
}

TEST_F(CliInputTest, RemovesCarriageReturns) {
  type("chicken\r\n");

  EXPECT_TRUE(Contains(update(), "# chicken\r\n"));
}

TEST_F(CliInputTest, DoesNothingWithoutInput) {
  EXPECT_EQ(update(), "");
}

TEST_F(CliInputTest, ExecRunsTheInputAtOnce) {
  EXPECT_TRUE(Contains(output([&] { console->exec("chicken"); }), "# chicken"));
  EXPECT_EQ(output([&] { console->exec(""); }), "");
}

TEST_F(CliInputTest, ExecFileQueuesTheLinesOfTheFile) {
  writeText("/script.txt", "info\nchicken\n");

  EXPECT_EQ(output([&] { console->execFile("/script.txt"); }), "");
  EXPECT_TRUE(Contains(update(), "# info"));
  EXPECT_TRUE(Contains(update(), "# chicken"));
  EXPECT_EQ(runQueued(3), "");
}

TEST_F(CliInputTest, ExecFileRunsTheFileBeforeWhatIsAlreadyQueued) {
  writeText("/first.txt", "chicken\n");
  writeText("/second.txt", "info\n");

  console->execFile("/first.txt");
  console->execFile("/second.txt");

  const std::string printed = runQueued(8);

  EXPECT_LT(printed.find("# info"), printed.find("# chicken"));
}

TEST_F(CliInputTest, ExecFileOfAMissingFileQueuesNothing) {
  console->execFile("/missing.txt");

  EXPECT_EQ(update(), "");
}

TEST_F(CliInputTest, SerialInputRunsBeforeTheQueue) {
  writeText("/script.txt", "chicken\n");
  console->execFile("/script.txt");
  type("info\n");

  EXPECT_TRUE(Contains(update(), "# info"));
  EXPECT_TRUE(Contains(update(), "# chicken"));
}

TEST_F(CliInputTest, TheQueueWaitsForAScan) {
  writeText("/script.txt", "chicken\n");
  console->execFile("/script.txt");
  output([] { scan.start(SCAN_MODE_SNIFFER, 0, SCAN_MODE_OFF, 0, false, 1); });

  EXPECT_EQ(update(), "");

  output([] { scan.stop(); });

  EXPECT_TRUE(Contains(update(), "# chicken"));
}

TEST_F(CliInputTest, TheQueueWaitsForAnAttack) {
  writeText("/script.txt", "chicken\n");
  console->execFile("/script.txt");
  output([] { attack.start(true, false, false, false, false, 0); });

  EXPECT_EQ(update(), "");

  output([] { attack.stop(); });

  EXPECT_TRUE(Contains(update(), "# chicken"));
}

TEST_F(CliInputTest, SerialInputRunsDuringAScan) {
  output([] { scan.start(SCAN_MODE_SNIFFER, 0, SCAN_MODE_OFF, 0, false, 1); });
  type("chicken\n");

  EXPECT_TRUE(Contains(update(), "# chicken"));
}

TEST_F(CliInputTest, InputIsQueuedWhileDelayed) {
  console->enableDelay(100000);
  type("chicken\n");

  EXPECT_EQ(update(), "");
  EXPECT_EQ(update(), "");
}

TEST_F(CliInputTest, TheNextInputAfterADelayResumesTheCommandLine) {
  console->enableDelay(20);
  EXPECT_EQ(output([&] { console->exec("chicken"); }), "");

  delay(30);
  // The delay is only noticed by exec(), so the queue still waits.
  EXPECT_EQ(update(), "");

  const std::string printed = output([&] { console->exec("info"); });

  EXPECT_TRUE(Contains(printed, "Command Line resumed"));
  EXPECT_TRUE(Contains(printed, "# info"));
  EXPECT_TRUE(Contains(update(), "# chicken"));
}

TEST_F(CliInputTest, StopClearsTheQueue) {
  writeText("/script.txt", "chicken\n");
  console->execFile("/script.txt");

  EXPECT_TRUE(Contains(output([&] { console->stop(); }), "Cleared CLI command queue"));
  EXPECT_EQ(update(), "");
}

TEST_F(CliInputTest, EnableAndDisableReportTheState) {
  EXPECT_FALSE(console->isEnabled());
  EXPECT_TRUE(Contains(output([&] { console->enable(); }), "Serial interface enabled"));
  EXPECT_TRUE(console->isEnabled());
  EXPECT_TRUE(Contains(output([&] { console->disable(); }), "Serial interface disabled"));
  EXPECT_FALSE(console->isEnabled());
}

TEST_F(CliInputTest, LoadCreatesAndRunsTheDefaultAutostartFile) {
  output([&] { console->load(); });

  EXPECT_EQ(readText("/autostart.txt"), String("scan -t 5s\nsysinfo\n"));
  EXPECT_TRUE(Contains(update(), "# scan -t 5s"));
  EXPECT_TRUE(scan.isScanning());
  EXPECT_EQ(update(), "");

  output([] { scan.stop(); });

  EXPECT_TRUE(Contains(update(), "# sysinfo"));
}

TEST_F(CliInputTest, LoadRunsTheGivenFile) {
  writeText("/mine.txt", "chicken\n");

  output([&] { console->load("/mine.txt"); });

  EXPECT_TRUE(Contains(update(), "# chicken"));
  EXPECT_FALSE(LittleFS.exists("/autostart.txt"));
}

// ===== line splitting ===== //

TEST_F(CliInputTest, SplitsCommandsAtTwoSemicolons) {
  const std::string printed = run("chicken;;info");

  EXPECT_TRUE(Contains(printed, "# chicken\r\n"));
  EXPECT_TRUE(Contains(printed, "# info\r\n"));
}

TEST_F(CliInputTest, IgnoresEmptyCommandsBetweenSemicolons) {
  EXPECT_EQ(run(";;"), "");
  EXPECT_EQ(countOf(run(";;;;chicken;;"), "# "), 1u);
}

TEST_F(CliInputTest, KeepsEscapedSemicolons) {
  run("write /a.txt one\\;;two");

  EXPECT_EQ(readText("/a.txt"), String("one;;two\n"));
}

TEST_F(CliInputTest, RunCommandDoesNotSplitAtSemicolons) {
  EXPECT_TRUE(Contains(output([&] { console->runCommand("chicken;;info"); }),
                       "ERROR: command \"chicken;;info\" not found :("));
}

TEST_F(CliInputTest, KeepsSpacesBetweenQuotes) {
  run("write /a.txt \"one  two\"   three");

  EXPECT_EQ(readText("/a.txt"), String("one  two three\n"));
}

TEST_F(CliInputTest, KeepsEscapedSpacesQuotesAndBackslashes) {
  run("write /a.txt one\\ \\ two \\\"three\\\" four\\\\five");

  EXPECT_EQ(readText("/a.txt"), String("one  two \"three\" four\\five\n"));
}

TEST_F(CliInputTest, TurnsEmptyQuotesIntoASpace) {
  run("write /a.txt \"\"");

  EXPECT_EQ(readText("/a.txt"), String(" \n"));
}

TEST_F(CliInputTest, TakesTheRestOfAnUnbalancedQuoteAsOneArgument) {
  run("add ssid \"fake net -wpa2");

  ASSERT_EQ(ssids.count(), 1);
  EXPECT_EQ(ssids.getName(0), String("fake net -wpa2"));
  EXPECT_FALSE(ssids.getWPA2(0));
}

TEST_F(CliInputTest, IgnoresALineOfOnlySpaces) {
  EXPECT_EQ(run("   "), "");
}

TEST_F(CliInputTest, ReadsOnlyTheFirst512Characters) {
  String line = "write /a.txt ";

  while (line.length() < 510) line += 'a';
  line += "bcdef";
  run(line);

  const String content = readText("/a.txt");

  EXPECT_EQ(content.length(), 512u - 13u + 1u);  // and the newline
  EXPECT_TRUE(content.endsWith("abc\n"));  // "def" is past the limit
}

TEST_F(CliInputTest, ReadsALineLongerThan512CharactersFromTheSerialInput) {
  type("chicken" + std::string(600, ' ') + "info\n");

  EXPECT_TRUE(Contains(update(), "# chicken"));
}

// ===== comments, echo and case ===== //

TEST_F(CliInputTest, PrintsCommentsWithoutThePrefix) {
  const std::string printed = run("// a comment");

  EXPECT_EQ(printed, "// a comment\r\n");
}

TEST_F(CliInputTest, PrintsCommentsWhenTheEchoIsOff) {
  disableEcho();

  EXPECT_EQ(run("// a comment"), "// a comment\r\n");
}

TEST_F(CliInputTest, DoesNotPrintTheCommandWhenTheEchoIsOff) {
  disableEcho();

  const std::string printed = run("info");

  EXPECT_EQ(countOf(printed, "# info"), 0u);
  EXPECT_TRUE(Contains(printed, "ESP8266 Deauther"));
}

TEST_F(CliInputTest, IgnoresTheCaseOfKeywords) {
  run("ADD SSID Fake -WPA2");

  ASSERT_EQ(ssids.count(), 1);
  EXPECT_EQ(ssids.getName(0), String("Fake"));
  EXPECT_TRUE(ssids.getWPA2(0));
}

TEST_F(CliInputTest, ReportsAnUnknownCommand) {
  EXPECT_TRUE(Contains(run("bogus 1"), "ERROR: command \"bogus 1\" not found :("));
}

}  // namespace
