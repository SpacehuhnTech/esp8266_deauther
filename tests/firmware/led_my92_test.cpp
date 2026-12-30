#include <gtest/gtest.h>

#include "A_config.h"
#include "led.h"
#include "pins.h"

TEST(LedMy92Test, TheDriverIsBuiltFromTheBoardDefines) {
  EXPECT_EQ(fake::my92().model, LED_MY92_MODEL);
  EXPECT_EQ(fake::my92().chips, LED_NUM);
  EXPECT_EQ(fake::my92().di, LED_MY92_DATA);
  EXPECT_EQ(fake::my92().dcki, LED_MY92_CLK);
}

TEST(LedMy92Test, SetupSetsTheRangeAndConfiguresNoPin) {
  pins::reset();

  led::setup();

  const std::vector<pins::Call> expected = {
    { pins::Function::ANALOG_WRITE_RANGE, -1, 0xff }
  };

  EXPECT_EQ(pins::calls(), expected);
}

TEST(LedMy92Test, SetupTurnsTheChannelsOffAtTheModeBrightness) {
  const unsigned before = fake::my92().updates;

  led::setup();

  EXPECT_EQ(fake::my92().channels[LED_MY92_CH_R], 0u);
  EXPECT_EQ(fake::my92().channels[LED_MY92_CH_G], 0u);
  EXPECT_EQ(fake::my92().channels[LED_MY92_CH_B], 0u);
  EXPECT_EQ(fake::my92().channels[LED_MY92_CH_BRIGHTNESS], static_cast<unsigned>(LED_MODE_BRIGHTNESS));
  EXPECT_TRUE(fake::my92().state);
  EXPECT_EQ(fake::my92().updates, before + 1);
}

TEST(LedMy92Test, SetColorWritesTheChannels) {
  const unsigned updates = fake::my92().updates;

  led::setColor(1, 2, 3);

  EXPECT_EQ(fake::my92().channels[LED_MY92_CH_R], 1u);
  EXPECT_EQ(fake::my92().channels[LED_MY92_CH_G], 2u);
  EXPECT_EQ(fake::my92().channels[LED_MY92_CH_B], 3u);
  EXPECT_EQ(fake::my92().channels[LED_MY92_CH_BRIGHTNESS], static_cast<unsigned>(LED_MODE_BRIGHTNESS));
  EXPECT_TRUE(fake::my92().state);
  EXPECT_EQ(fake::my92().updates, updates + 1);
}
