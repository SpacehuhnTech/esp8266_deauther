// What DisplayUI draws on each screen, on the fake display.
#include "display_fixture.h"

extern String center(String a, int len);

namespace {

using Texts = std::vector<std::string>;

// A row centered in the 18 characters of the screen.
std::string centered(const String& text) {
  return center(text, 18).c_str();
}

class DisplayScreenTest : public DisplayTest {
  protected:
    // The frame after `ms` more have passed.
    Texts frameAfter(uint32_t ms) {
      currentTime += ms;
      return frame();
    }

    // Hands the sniffer `frames` frames, `deauths` of them deauthentications,
    // then lets a second pass, which adds them to the packet list.
    void sniffSecond(int frames, int deauths = 0) {
      uint8_t data[28] = { 0 };

      for (int i = 0; i < frames; i++) {
        data[12] = i < deauths ? 0xc0 : 0x80;
        scan.sniffer(data, sizeof(data));
      }
      currentTime += 1001;
      scan.update();
    }

    void startSniffer(uint8_t channel) {
      scan.start(SCAN_MODE_SNIFFER, 0, SCAN_MODE_OFF, 0, false, channel);
      ui->setMode(DISPLAY_MODE::PACKETMONITOR);
    }
};

// ===== frames ===== //

TEST_F(DisplayScreenTest, FramesAreOnlyRedrawnAfterTheDrawInterval) {
  frame();
  const int frames = fake::display.clears;

  ui->update();
  currentTime += 100;
  ui->update();
  EXPECT_EQ(frames, fake::display.clears);

  currentTime += 1;
  ui->update();
  EXPECT_EQ(frames + 1, fake::display.clears);

  ui->update(true);
  EXPECT_EQ(frames + 2, fake::display.clears);
}

TEST_F(DisplayScreenTest, RowsAreTwelvePixelsApart) {
  frame();

  for (size_t i = 0; i < fake::display.texts.size(); i++) {
    EXPECT_EQ(0, fake::display.texts[i].x);
    EXPECT_EQ(static_cast<int>(i) * 12, fake::display.texts[i].y);
  }
}

TEST_F(DisplayScreenTest, UnicodeCharactersAreDrawnAsQuestionMarks) {
  ssids.add("caf\xc3\xa9", true, 1, false);
  choose("SELECT");
  choose("SSIDs ");

  goTo("caf");

  EXPECT_EQ("caf?", cursor());
}

// ===== horizontal scrolling ===== //

class DisplayScrollTest : public DisplayScreenTest {
  protected:
    const std::string name = "abcdefghijklmnopqrstuvwx";  // 24 characters

    void SetUp() override {
      DisplayScreenTest::SetUp();
      ssids.add(name.c_str(), true, 1, false);
      choose("SELECT");
      choose("SSIDs ");
      goTo("abc");
    }

    // The selected row, which is the fourth one.
    std::string row(uint32_t after) {
      return frameAfter(after).at(3);
    }

    // The 17 characters shown when `offset` characters have scrolled by.
    std::string window(size_t offset) {
      return "|" + (name + name).substr(offset, 17);
    }
};

TEST_F(DisplayScrollTest, ALongEntryIsCutWhileSelected) {
  EXPECT_EQ(window(0), row(0));
}

TEST_F(DisplayScrollTest, ALongEntryIsWholeWhileNotSelected) {
  click(BUTTON_UP);

  EXPECT_EQ(" " + name, row(0));
}

TEST_F(DisplayScrollTest, ScrollingStartsAfterTwoSeconds) {
  EXPECT_EQ(window(0), row(2000));
  EXPECT_EQ(window(0), row(0));

  row(1);  // the offset moves after this frame is drawn

  EXPECT_EQ(window(1), row(0));
}

TEST_F(DisplayScrollTest, ScrollingMovesOneCharacterEveryHalfSecond) {
  row(2001);

  EXPECT_EQ(window(1), row(500));
  EXPECT_EQ(window(1), row(0));
  row(1);
  EXPECT_EQ(window(2), row(0));
}

TEST_F(DisplayScrollTest, ScrollingRestartsAfterTheWholeEntry) {
  row(2001);
  for (size_t offset = 1; offset <= name.size(); offset++) EXPECT_EQ(window(offset), row(501));

  EXPECT_EQ(window(0), row(0));
}

TEST_F(DisplayScrollTest, AButtonPressRestartsScrolling) {
  row(2001);
  row(501);

  click(BUTTON_B);
  choose("SSIDs ");
  goTo("abc");

  EXPECT_EQ(window(0), row(0));
}

TEST_F(DisplayScreenTest, AnEntryShorterThanTheScreenDoesNotScroll) {
  ssids.add("abcdefghijklmnopq", true, 1, false);  // 17 characters
  choose("SELECT");
  choose("SSIDs ");
  goTo("abc");

  frameAfter(2001);

  EXPECT_EQ("|abcdefghijklmnopq", frameAfter(501).at(3));
}

// ===== intro ===== //

TEST_F(DisplayScreenTest, IntroShowsTheFirmware) {
  ui->setMode(DISPLAY_MODE::INTRO);

  const Texts rows = frame();

  ASSERT_EQ(4u, rows.size());
  EXPECT_EQ(centered("by @Spacehuhn"), rows[1]);
  EXPECT_EQ(centered(DISPLAY_TEXT), rows[2]);
  EXPECT_EQ(centered(DEAUTHER_VERSION), rows[3]);
  EXPECT_EQ(DISPLAY_MODE::INTRO, ui->getMode());
}

TEST_F(DisplayScreenTest, IntroStartsWithTheFirmwareName) {
  ui->setMode(DISPLAY_MODE::INTRO);

  EXPECT_EQ(centered("ESP8266 Deauther"), frame().at(0));
}

TEST_F(DisplayScreenTest, IntroGivesWayToTheRandomClock) {
  ui->setMode(DISPLAY_MODE::INTRO);

  frameAfter(2499);
  EXPECT_EQ(DISPLAY_MODE::INTRO, ui->getMode());

  frameAfter(1);
  EXPECT_EQ(DISPLAY_MODE::CLOCK_DISPLAY, ui->getMode());
  EXPECT_EQ(0, memcmp(ui->clockApp.font, Random_Plain_24, sizeof(Random_Plain_24)));
  ASSERT_EQ(1u, frame().size());
  EXPECT_NE(std::string::npos, drawnTexts()[0].find('/'));
}

TEST_F(DisplayScreenTest, IntroAnimatesWhileAScanRuns) {
  scan.start(SCAN_MODE_APS, 0, SCAN_MODE_OFF, 0, true, 1);
  ui->setMode(DISPLAY_MODE::INTRO);

  EXPECT_EQ(4u, frameAfter(2499).size());
  EXPECT_EQ("> Scanning        ", frameAfter(1).at(4));
  EXPECT_EQ("> Scanning        ", frameAfter(1499).at(4));
  EXPECT_EQ("> Scanning.       ", frameAfter(1).at(4));
  EXPECT_EQ("> Scanning..      ", frameAfter(1500).at(4));
  EXPECT_EQ("> Scanning...     ", frameAfter(1500).at(4));
  EXPECT_EQ(DISPLAY_MODE::INTRO, ui->getMode());
}

// ===== loading scan ===== //

TEST_F(DisplayScreenTest, LoadingScanShowsTheTargetsAndNoLimit) {
  scan.start(SCAN_MODE_APS, 0, SCAN_MODE_OFF, 0, true, 1);
  addStation(5, addAccesspoint("alpha", 1, 6), 6);
  addAccesspoint("beta", 2, 11);
  ui->setMode(DISPLAY_MODE::LOADSCAN);

  EXPECT_EQ((Texts{ "Scan for       APs", "APs              2", "STs              1", "Pkts           0/s",
                    centered("No limit") }),
            frame());
}

TEST_F(DisplayScreenTest, LoadingScanShowsThePercentageOfATimedScan) {
  addAccesspoint("alpha", 1, 6);
  scan.start(SCAN_MODE_STATIONS, 30000, SCAN_MODE_OFF, 0, false, 6);
  ui->setMode(DISPLAY_MODE::LOADSCAN);

  const Texts rows = frameAfter(7500);

  EXPECT_EQ("Scan for       STs", rows.at(0));
  EXPECT_EQ(centered("25%"), rows.at(4));
}

TEST_F(DisplayScreenTest, LoadingScanShowsAFinishedScan) {
  ui->setMode(DISPLAY_MODE::LOADSCAN);

  const Texts rows = frame();

  EXPECT_EQ("Scan for         -", rows.at(0));
  EXPECT_EQ(centered("Done"), rows.at(4));
}

// ===== packet monitor ===== //

TEST_F(DisplayScreenTest, PacketMonitorWithoutPacketsHasNoLines) {
  startSniffer(1);

  EXPECT_EQ((Texts{ "Ch 1 [0]     0pkts" }), frame());
  EXPECT_TRUE(fake::display.lines.empty());
}

TEST_F(DisplayScreenTest, PacketMonitorShowsTheChannelDeauthsAndRate) {
  startSniffer(11);

  sniffSecond(12, 3);

  EXPECT_EQ((Texts{ "Ch11 [3]    12pkts" }), frame());
}

TEST_F(DisplayScreenTest, PacketMonitorDrawsTwoLinesPerSecondScaledToTheBusiest) {
  startSniffer(1);
  sniffSecond(10);
  sniffSecond(5);

  frame();

  ASSERT_EQ(128u, fake::display.lines.size());
  for (int x = 0; x < 128; x++) {
    const fake::Line& line = fake::display.lines[x];
    // 50 pixels for the busiest second, above the baseline at 63.
    const int top = x >= 126 ? 38 : x >= 124 ? 13 : 63;

    EXPECT_EQ(x, line.x0);
    EXPECT_EQ(x, line.x1);
    EXPECT_EQ(63, line.y0);
    EXPECT_EQ(top, line.y1) << x;
  }
}

// ===== clock ===== //

TEST_F(DisplayScreenTest, ClockIsCenteredInItsFont) {
  choose("CLOCK");
  choose("CLOCK DISPLAY");

  frame();

  ASSERT_EQ(1u, fake::display.texts.size());
  const fake::Text& text = fake::display.texts[0];

  EXPECT_EQ(64, text.x);
  EXPECT_EQ(20, text.y);
  EXPECT_EQ(TEXT_ALIGN_CENTER, text.alignment);
  EXPECT_EQ(ui->clockApp.font, text.font);
  ASSERT_EQ(5u, text.text.size());
  EXPECT_EQ(':', text.text[2]);
}

// ===== button test and resetting ===== //

TEST_F(DisplayScreenTest, ButtonTestShowsUpAndDown) {
  ui->setMode(DISPLAY_MODE::BUTTON_TEST);
  const Texts released = frame();

  ASSERT_EQ(4u, released.size());
  EXPECT_EQ("UP:false", released[0]);
  EXPECT_EQ("DOWN:false", released[1]);

  pins::setLevel(BUTTON_UP, LOW);
  EXPECT_EQ("UP:true", frame()[0]);
  pins::setLevel(BUTTON_DOWN, LOW);
  EXPECT_EQ("DOWN:true", frame()[1]);
}

TEST_F(DisplayScreenTest, ButtonTestLabelsAAndB) {
  GTEST_SKIP() << "Known bug #165";

  ui->setMode(DISPLAY_MODE::BUTTON_TEST);

  pins::setLevel(BUTTON_A, LOW);
  const Texts a = frame();
  EXPECT_EQ("A:true", a.at(2));
  EXPECT_EQ("B:false", a.at(3));
}

TEST_F(DisplayScreenTest, ResettingScreenShowsItsMessage) {
  ui->setMode(DISPLAY_MODE::RESETTING);

  EXPECT_EQ((Texts{ centered("Resetting...") }), frame());
  EXPECT_EQ(24, fake::display.texts[0].y);
}

}  // namespace
