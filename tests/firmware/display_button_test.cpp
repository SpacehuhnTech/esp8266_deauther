// DisplayUI's four buttons, in each display mode.
#include "display_fixture.h"

namespace {

using Texts = std::vector<std::string>;

class DisplayButtonTest : public DisplayTest {
  protected:
    void press(uint8_t pin) {
      pins::setLevel(pin, LOW);
      tick(10);
    }

    // Shows a clock screen from the main menu.
    void openClock(const char* entry) {
      choose("CLOCK");
      choose(entry);
    }

    void openPacketMonitor() {
      wifi_channel = 6;
      choose("PACKET MONITOR");
    }

    void openLoadingScan() {
      choose("SCAN");
      choose("SCAN APs");
    }

    void expectMenuAgain() {
      EXPECT_EQ(DISPLAY_MODE::MENU, ui->getMode());
      EXPECT_TRUE(hasMenuFont());
      EXPECT_EQ(TEXT_ALIGN_LEFT, fake::display.alignment);
    }
};

// ===== menu ===== //

TEST_F(DisplayButtonTest, DownMovesTheCursorAndWrapsToTheTop) {
  click(BUTTON_DOWN);
  EXPECT_EQ("SELECT", cursor());

  const size_t size = entries().size();

  for (size_t i = 1; i < size; i++) click(BUTTON_DOWN);
  EXPECT_EQ("SCAN", cursor());
}

TEST_F(DisplayButtonTest, UpMovesTheCursorAndWrapsToTheBottom) {
  click(BUTTON_UP);
#ifdef HIGHLIGHT_LED
  EXPECT_EQ((Texts{ "|LED" }), frame());  // the second page
#else
  EXPECT_EQ("CLOCK", cursor());
#endif

  click(BUTTON_UP);
#ifdef HIGHLIGHT_LED
  EXPECT_EQ("CLOCK", cursor());
#else
  EXPECT_EQ("PACKET MONITOR", cursor());
#endif
}

TEST_F(DisplayButtonTest, MenusWithMoreThanFiveEntriesShowPagesOfFive) {
  choose("CLOCK");

  EXPECT_EQ((Texts{ " [BACK]", "|PREDATOR CLOCK", " CRYPTIC CLOCK", " RANDOM CLOCK", " CLOCK DISPLAY" }), frame());

  goTo("SET CLOCK");
  EXPECT_EQ((Texts{ "|SET CLOCK" }), frame());
  EXPECT_EQ(0, fake::display.texts.at(0).y);

  click(BUTTON_DOWN);
  EXPECT_EQ("[BACK]", cursor());
}

TEST_F(DisplayButtonTest, HoldingDownMovesOnceEvery250Ms) {
  press(BUTTON_DOWN);
  tick(240);
  EXPECT_EQ("SCAN", cursor());

  tick(10);
  EXPECT_EQ("SELECT", cursor());

  tick(250);
  EXPECT_EQ("ATTACK", cursor());

  pins::setLevel(BUTTON_DOWN, HIGH);
  tick(10);
  tick(50);
  EXPECT_EQ("ATTACK", cursor());  // the release is not a click
}

TEST_F(DisplayButtonTest, HoldingUpMovesOnceEvery250Ms) {
  click(BUTTON_DOWN);
  click(BUTTON_DOWN);

  press(BUTTON_UP);
  tick(240);
  EXPECT_EQ("ATTACK", cursor());

  tick(10);
  EXPECT_EQ("SELECT", cursor());

  tick(250);
  EXPECT_EQ("SCAN", cursor());

  tick(250);  // wraps
  EXPECT_NE("SCAN", cursor());
}

TEST_F(DisplayButtonTest, HoldingDownWrapsToTheTop) {
  click(BUTTON_UP);

  hold(BUTTON_DOWN);

  EXPECT_EQ("SCAN", cursor());
}

TEST_F(DisplayButtonTest, HoldingAOpensTheDetailsAfter800Ms) {
  addAccesspoint("alpha", 1, 6);
  choose("SELECT");
  choose("APs ");

  press(BUTTON_A);
  tick(790);
  EXPECT_EQ(" alpha", cursor());
  EXPECT_EQ(1, std::count(fake::display.texts.front().text.begin(), fake::display.texts.front().text.end(), 'B'));

  tick(10);
  EXPECT_EQ((Texts{ " [BACK]", "| alpha", " Encryption:WPA2", " RSSI:-50", " Channel:6" }), frame());

  pins::setLevel(BUTTON_A, HIGH);
  tick(10);
  tick(50);
  EXPECT_FALSE(accesspoints.getSelected(0));
}

TEST_F(DisplayButtonTest, HoldingAOnAnEntryWithoutHoldActionDoesNothing) {
  hold(BUTTON_A);

  EXPECT_EQ("SCAN", cursor());
}

TEST_F(DisplayButtonTest, BGoesBackToTheParentMenu) {
  choose("SCAN");

  click(BUTTON_B);

  EXPECT_EQ((Texts{ "|SCAN", " SELECT", " ATTACK", " PACKET MONITOR", " CLOCK" }), frame());
}

TEST_F(DisplayButtonTest, BDoesNothingInTheMainMenu) {
  click(BUTTON_DOWN);

  click(BUTTON_B);

  EXPECT_EQ("SELECT", cursor());
}

TEST_F(DisplayButtonTest, BHasNoHoldAction) {
  choose("SCAN");

  hold(BUTTON_B);  // the release is still a click

  EXPECT_EQ("SCAN", cursor());
}

// ===== packet monitor ===== //

TEST_F(DisplayButtonTest, UpAndDownChangeTheChannelInThePacketMonitor) {
  openPacketMonitor();

  click(BUTTON_UP);
  EXPECT_EQ(7, fake::radio.channel);
  wifi_channel = 7;

  hold(BUTTON_UP);
  EXPECT_EQ(8, fake::radio.channel);
  wifi_channel = 8;

  click(BUTTON_DOWN);
  EXPECT_EQ(7, fake::radio.channel);
  wifi_channel = 7;

  hold(BUTTON_DOWN);
  EXPECT_EQ(6, fake::radio.channel);
}

TEST_F(DisplayButtonTest, TheChannelWrapsInThePacketMonitor) {
  openPacketMonitor();

  wifi_channel = 14;
  click(BUTTON_UP);
  EXPECT_EQ(1, fake::radio.channel);

  wifi_channel = 1;
  click(BUTTON_DOWN);
  EXPECT_EQ(14, fake::radio.channel);
}

TEST_F(DisplayButtonTest, AAndBLeaveThePacketMonitorAndStopTheSniffer) {
  for (uint8_t button : { BUTTON_A, BUTTON_B }) {
    openPacketMonitor();

    click(button);

    EXPECT_FALSE(scan.isScanning()) << int(button);
    EXPECT_EQ(DISPLAY_MODE::MENU, ui->getMode()) << int(button);
    goTo("SCAN");
  }
}

TEST_F(DisplayButtonTest, HoldingADoesNothingInThePacketMonitor) {
  openPacketMonitor();

  press(BUTTON_A);
  tick(800);

  EXPECT_EQ(DISPLAY_MODE::PACKETMONITOR, ui->getMode());
  EXPECT_TRUE(scan.isScanning());
}

// ===== loading scan ===== //

TEST_F(DisplayButtonTest, AAndBStopAScanFromTheLoadingScreen) {
  for (uint8_t button : { BUTTON_A, BUTTON_B }) {
    openLoadingScan();

    click(button);

    EXPECT_FALSE(scan.isScanning()) << int(button);
    EXPECT_EQ(DISPLAY_MODE::MENU, ui->getMode()) << int(button);
    choose("[BACK]");
  }
}

TEST_F(DisplayButtonTest, UpAndDownDoNothingOnTheLoadingScreen) {
  openLoadingScan();
  fake::radio.channels.clear();

  click(BUTTON_UP);
  click(BUTTON_DOWN);
  hold(BUTTON_UP);
  hold(BUTTON_DOWN);

  EXPECT_EQ(DISPLAY_MODE::LOADSCAN, ui->getMode());
  EXPECT_TRUE(scan.isScanning());
  EXPECT_TRUE(fake::radio.channels.empty());
}

// ===== clock ===== //

TEST_F(DisplayButtonTest, AAndBLeaveTheClockSetScreen) {
  choose("CLOCK");

  for (uint8_t button : { BUTTON_A, BUTTON_B }) {
    SCOPED_TRACE(int(button));
    choose("SET CLOCK");

    click(button);

    expectMenuAgain();
  }
}

TEST_F(DisplayButtonTest, ALeavesTheClockDisplay) {
  openClock("CRYPTIC CLOCK");

  click(BUTTON_A);

  expectMenuAgain();
}

TEST_F(DisplayButtonTest, BLeavesTheClockDisplay) {
  GTEST_SKIP() << "Known bug #62";

  openClock("CRYPTIC CLOCK");

  click(BUTTON_B);

  expectMenuAgain();
}

TEST_F(DisplayButtonTest, UpAndDownDoNothingOnTheClockDisplay) {
  openClock("CLOCK DISPLAY");
  const Texts before = frame();

  click(BUTTON_UP);
  hold(BUTTON_UP);
  click(BUTTON_DOWN);
  hold(BUTTON_DOWN);

  EXPECT_EQ(DISPLAY_MODE::CLOCK_DISPLAY, ui->getMode());
  EXPECT_EQ(before, frame());
}

// ===== other screens ===== //

TEST_F(DisplayButtonTest, AOrBLeaveTheButtonTest) {
  for (uint8_t button : { BUTTON_A, BUTTON_B }) {
    SCOPED_TRACE(int(button));
    ui->setMode(DISPLAY_MODE::BUTTON_TEST);

    click(button);

    expectMenuAgain();
  }
}

TEST_F(DisplayButtonTest, UpDownAndAHeldAStayOnTheButtonTest) {
  ui->setMode(DISPLAY_MODE::BUTTON_TEST);

  for (uint8_t button : { BUTTON_UP, BUTTON_DOWN }) {
    click(button);
    hold(button);
  }
  hold(BUTTON_A);  // the hold suppresses the click

  EXPECT_EQ(DISPLAY_MODE::BUTTON_TEST, ui->getMode());
}

TEST_F(DisplayButtonTest, ButtonsDoNothingOnTheIntroAndResettingScreens) {
  for (DISPLAY_MODE mode : { DISPLAY_MODE::INTRO, DISPLAY_MODE::RESETTING }) {
    // The intro screen is not left while the frames are not drawn.
    ui->setMode(mode);

    for (uint8_t button : { BUTTON_UP, BUTTON_DOWN, BUTTON_A, BUTTON_B }) {
      click(button);
      hold(button);
    }

    EXPECT_EQ(mode, ui->getMode());
  }
  ui->setMode(DISPLAY_MODE::MENU);
  EXPECT_EQ("SCAN", cursor());
}

// ===== display off ===== //

TEST_F(DisplayButtonTest, ButtonsDoNothingWhileTheDisplayIsOff) {
  choose("SCAN");
  ui->off();

  for (uint8_t button : { BUTTON_UP, BUTTON_DOWN, BUTTON_A, BUTTON_B }) {
    click(button);
    hold(button);
  }
  ui->on();

  EXPECT_EQ(DISPLAY_MODE::MENU, ui->getMode());
  EXPECT_EQ("SCAN AP + ST", cursor());
  EXPECT_FALSE(scan.isScanning());
}

}  // namespace
