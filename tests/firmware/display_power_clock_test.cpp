// DisplayUI's setup, turning the display on and off, its timeout, and setting
// the clock.
#include "display_fixture.h"

namespace {

class DisplayPowerTest : public DisplayTest {
  protected:
    // Runs `code` and returns what it printed.
    template<typename Code>
    static std::string output(Code code) {
      ::testing::internal::CaptureStdout();
      code();
      return ::testing::internal::GetCapturedStdout();
    }

    static void setTimeout(uint32_t seconds) {
      display_settings_t display = settings::getDisplaySettings();

      display.timeout = seconds;
      settings::setDisplaySettings(display);
    }

    // Polls the display `ms` later.
    std::string updateAfter(uint32_t ms) {
      currentTime += ms;
      return output([this] {
        ui->update();
      });
    }

    static bool printed(const std::string& out, const char* message) {
      return out.find(str(message).c_str()) != std::string::npos;
    }
};

// ===== on and off ===== //

TEST_F(DisplayPowerTest, OffAndOnSwitchTheScreenAndReportIt) {
  const std::string off = output([this] {
    ui->off();
  });

  EXPECT_EQ(1, fake::display.offs);
  EXPECT_TRUE(printed(off, D_MSG_DISPLAY_OFF)) << off;

  const std::string on = output([this] {
    ui->on();
  });

  EXPECT_EQ(1, fake::display.ons);
  EXPECT_TRUE(printed(on, D_MSG_DISPLAY_ON)) << on;
}

TEST_F(DisplayPowerTest, NothingWorksBeforeSetup) {
  ui->~DisplayUI();
  std::free(ui);
  createUi();
  fake::display = fake::Display();

  const std::string out = output([this] {
    ui->on();
    ui->off();
    ui->update(true);
  });

  const std::string error = str(D_ERROR_NOT_ENABLED).c_str();

  EXPECT_NE(out.find(error), out.rfind(error)) << out;  // once for each
  EXPECT_EQ(0, fake::display.ons);
  EXPECT_EQ(0, fake::display.offs);
  EXPECT_EQ(0, fake::display.clears);
}

// ===== timeout ===== //

TEST_F(DisplayPowerTest, TheDisplayTurnsOffAfterTheTimeout) {
  setTimeout(10);

  EXPECT_EQ("", updateAfter(10000));
  EXPECT_EQ(0, fake::display.offs);

  EXPECT_TRUE(printed(updateAfter(1), D_MSG_DISPLAY_OFF));
  EXPECT_EQ(1, fake::display.offs);

  updateAfter(10000);
  EXPECT_EQ(1, fake::display.offs);
  EXPECT_EQ(0, fake::display.ons);
}

TEST_F(DisplayPowerTest, AButtonPressRestartsTheTimeout) {
  setTimeout(10);
  updateAfter(9000);

  click(BUTTON_DOWN);
  updateAfter(9000);

  EXPECT_EQ(0, fake::display.offs);
}

TEST_F(DisplayPowerTest, TheFirstPressAfterTheTimeoutOnlyWakesTheDisplay) {
  setTimeout(10);
  updateAfter(10001);

  for (uint8_t button : { BUTTON_DOWN, BUTTON_A }) {
    const std::string out = output([this, button] {
      click(button);
    });

    EXPECT_TRUE(printed(out, D_MSG_DISPLAY_ON)) << out;
    EXPECT_EQ(1, fake::display.ons);
    EXPECT_EQ("SCAN", cursor());
    fake::display.ons = 0;
    updateAfter(10001);
  }

  click(BUTTON_DOWN);  // wakes
  click(BUTTON_DOWN);
  EXPECT_EQ("SELECT", cursor());
}

TEST_F(DisplayPowerTest, OnRestartsTheTimeout) {
  setTimeout(10);
  updateAfter(10001);

  ui->on();
  updateAfter(9000);

  EXPECT_EQ(1, fake::display.offs);
}

TEST_F(DisplayPowerTest, TheDisplayStaysOffWhenTurnedOff) {
  setTimeout(10);
  updateAfter(20000);  // timed out

  ui->off();
  updateAfter(1);

  EXPECT_EQ(0, fake::display.ons);
}

TEST_F(DisplayPowerTest, TheDisplayStaysOffWhenTurnedOffAfterARecentPress) {
  GTEST_SKIP() << "Known bug #164";

  setTimeout(10);
  currentTime += 20000;
  click(BUTTON_DOWN);

  ui->off();
  updateAfter(1);

  EXPECT_EQ(0, fake::display.ons);
}

TEST_F(DisplayPowerTest, ATimeoutOfZeroKeepsTheDisplayOn) {
  GTEST_SKIP() << "Known bug #68";

  setTimeout(0);

  updateAfter(1000);

  EXPECT_EQ(0, fake::display.offs);
}

// ===== clock ===== //

class DisplayClockTest : public DisplayTest {
  protected:
    void SetUp() override {
      DisplayTest::SetUp();
      choose("CLOCK");
      choose("SET CLOCK");
    }

    // The time on screen, as HH:MM.
    std::string shown() {
      return frame().at(0);
    }

    static int minutes(const std::string& time) {
      return std::stoi(time.substr(0, 2)) * 60 + std::stoi(time.substr(3, 2));
    }

    // Sets the clock: on the fake real-time clock, or one minute at a time.
    void setClock(int hour, int minute) {
#ifdef RTC_DS3231
      fake::rtc.hour   = hour;
      fake::rtc.minute = minute;
      shown();
#else
      const int clicks = (hour * 60 + minute - minutes(shown()) + 24 * 60) % (24 * 60);

      for (int i = 0; i < clicks; i++) click(BUTTON_UP);
#endif
    }
};

TEST_F(DisplayClockTest, UpAndDownChangeTheMinutes) {
  setClock(12, 30);

  click(BUTTON_UP);
  EXPECT_EQ("12:31", shown());

  click(BUTTON_DOWN);
  click(BUTTON_DOWN);
  EXPECT_EQ("12:29", shown());
}

TEST_F(DisplayClockTest, HoldingUpAndDownChangesTenMinutes) {
  setClock(12, 30);

  hold(BUTTON_UP);
  EXPECT_EQ("12:40", shown());

  hold(BUTTON_DOWN);
  hold(BUTTON_DOWN);
  EXPECT_EQ("12:20", shown());
}

TEST_F(DisplayClockTest, MinutesWrapIntoTheHour) {
  setClock(12, 59);

  click(BUTTON_UP);
  EXPECT_EQ("13:00", shown());

  click(BUTTON_DOWN);
  EXPECT_EQ("12:59", shown());
}

TEST_F(DisplayClockTest, HoursWrapAtMidnight) {
  setClock(23, 59);

  click(BUTTON_UP);
  EXPECT_EQ("00:00", shown());

  click(BUTTON_DOWN);
  EXPECT_EQ("23:59", shown());
}

TEST_F(DisplayClockTest, HoldingUpToTheNextHourWrapsIt) {
  setClock(23, 50);

  hold(BUTTON_UP);

  EXPECT_EQ("00:00", shown());
}

TEST_F(DisplayClockTest, HoldingUpCarriesTheMinutesIntoTheNextHour) {
  setClock(12, 55);

  hold(BUTTON_UP);

  EXPECT_EQ("13:05", shown());
}

TEST_F(DisplayClockTest, HoldingDownBorrowsTheMinutesFromTheHour) {
  setClock(13, 5);

  hold(BUTTON_DOWN);

  EXPECT_EQ("12:55", shown());
}

TEST_F(DisplayClockTest, HoldingUpCarriesTheMinutesPastMidnight) {
  setClock(23, 55);

  hold(BUTTON_UP);

  EXPECT_EQ("00:05", shown());
}

TEST_F(DisplayClockTest, HoldingDownBorrowsTheMinutesBeforeMidnight) {
  setClock(0, 5);

  hold(BUTTON_DOWN);

  EXPECT_EQ("23:55", shown());
}

// The buttons keep the seconds, so these set the time directly.
TEST_F(DisplayClockTest, SecondsOverflowCarriesIntoTheMinutesAndHours) {
  ui->setTime(12, 59, 75);

  EXPECT_EQ("13:00", shown());
#ifdef RTC_DS3231
  EXPECT_EQ(15, fake::rtc.second);
#endif
}

TEST_F(DisplayClockTest, SecondsUnderflowBorrowsFromTheMinutesAndHours) {
  ui->setTime(0, 0, -15);

  EXPECT_EQ("23:59", shown());
#ifdef RTC_DS3231
  EXPECT_EQ(45, fake::rtc.second);
#endif
}

#ifdef RTC_DS3231
TEST_F(DisplayClockTest, SetupSelectsTheTwentyFourHourMode) {
  EXPECT_EQ((std::vector<bool>{ false }), fake::rtc.clockModes);
}

TEST_F(DisplayClockTest, TheTimeIsReadFromTheRealTimeClock) {
  fake::rtc.hour   = 7;
  fake::rtc.minute = 8;

  EXPECT_EQ("07:08", shown());

  currentTime += 120000;  // the fake RTC does not move by itself
  EXPECT_EQ("07:08", shown());
}

TEST_F(DisplayClockTest, SettingTheTimeWritesTheRealTimeClock) {
  setClock(23, 59);
  fake::rtc.second = 42;
  shown();
  fake::rtc.writes = 0;

  click(BUTTON_UP);

  EXPECT_EQ(3, fake::rtc.writes);
  EXPECT_EQ(0, fake::rtc.hour);
  EXPECT_EQ(0, fake::rtc.minute);
  EXPECT_EQ(42, fake::rtc.second);
}
#else
TEST_F(DisplayClockTest, TheTimeAdvancesWithCurrentTime) {
  setClock(10, 30);

  for (int i = 0; i < 60; i++) {
    currentTime += 1000;
    ui->update(true);
  }

  EXPECT_EQ("10:31", shown());
}

TEST_F(DisplayClockTest, TheTimeDoesNotAdvanceWithoutCurrentTime) {
  setClock(10, 30);

  for (int i = 0; i < 120; i++) ui->update(true);

  EXPECT_EQ("10:30", shown());
}

TEST_F(DisplayClockTest, TheClockDoesNotRunFastAfterBoot) {
  GTEST_SKIP() << "Known bug #64";

  ui->~DisplayUI();
  std::free(ui);
  createUi();
  ui->setup();
  ui->setMode(DISPLAY_MODE::CLOCK);
  const std::string start = shown();

  for (int i = 0; i < 90; i++) ui->update(true);  // no time passes

  EXPECT_EQ(start, shown());
}
#endif

}  // namespace
