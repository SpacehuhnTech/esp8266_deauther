#include <gtest/gtest.h>

#include <LittleFS.h>
#include <littlefs_mock.h>

#include <cstring>

// language.h and oui.h are not self-contained: functions.h uses their
// globals (the character constants, the keyword strings, data_macs and
// data_vendors) without including them itself, relying on the sketch's own
// include order. functions.h itself has no include guard either, like
// Clock.h, so it can only be included from exactly one .cpp in the whole
// firmware_tests link unit — this is that one file.
#include "language.h"
#include "oui.h"
#include "functions.h"

namespace {

void setMac(uint8_t* mac, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t f) {
  mac[0] = a;
  mac[1] = b;
  mac[2] = c;
  mac[3] = d;
  mac[4] = e;
  mac[5] = f;
}

}  // namespace

// ===== UTF-8 ===== //

TEST(FunctionsUtf8Test, FixUtf8KeepsPlainAsciiUnchanged) {
  EXPECT_EQ(fixUtf8("hello"), "hello");
}

TEST(FunctionsUtf8Test, FixUtf8KeepsWellFormedTwoThreeAndFourByteCharacters) {
  // e-acute (2 bytes), euro sign (3 bytes) and a grinning face (4 bytes).
  String text = "h\xC3\xA9 \xE2\x82\xAC \xF0\x9F\x98\x80!";

  EXPECT_EQ(fixUtf8(text), text);
}

TEST(FunctionsUtf8Test, FixUtf8DropsABrokenMultiByteSequenceButKeepsItsAsciiBytes) {
  // 0xC3 announces a 2-byte character, but 'A' is not a continuation byte.
  String text = String("a") + "\xC3" + "Ab";

  EXPECT_EQ(fixUtf8(text), "aAb");
}

TEST(FunctionsUtf8Test, FixUtf8DropsASequenceCutOffAtTheEndOfTheString) {
  // 0xC3 announces a 2-byte character that never arrives.
  String text = String("a") + "\xC3";

  EXPECT_EQ(fixUtf8(text), "a");
}

TEST(FunctionsUtf8Test, RemoveUtf8StripsMultiByteCharactersEntirely) {
  String text = "h\xC3\xA9llo";  // "héllo"

  EXPECT_EQ(removeUtf8(text), "hllo");
}

TEST(FunctionsUtf8Test, ReplaceUtf8SubstitutesMultiByteCharactersWithTheGivenText) {
  String text = "h\xC3\xA9llo";  // "héllo"

  EXPECT_EQ(replaceUtf8(text, "?"), "h?llo");
}

TEST(FunctionsUtf8Test, Utf8LenCountsCharactersRatherThanBytes) {
  String text = "h\xC3\xA9llo";  // "héllo", 5 characters, 6 bytes

  EXPECT_EQ(utf8Len(text), 5);
}

// ===== eqls, keyword, escape ===== //

TEST(FunctionsKeywordTest, StrReturnsTheDecodedProgmemString) {
  EXPECT_EQ(str(SETUP_OK), "OK");
}

TEST(FunctionsKeywordTest, KeywordTruncatesAtTheFirstSlashOrComma) {
  EXPECT_EQ(keyword(CLI_ENABLE), "enable");  // "enable/d"
  EXPECT_EQ(keyword(CLI_WPA2), "wpa");       // "wpa/2,-wpa/2"
  EXPECT_EQ(keyword(CLI_ID), "id");          // "id,-i/d"
}

TEST(FunctionsKeywordTest, EqlsMatchesEverySlashOrCommaSeparatedAlternative) {
  EXPECT_TRUE(eqls("enable", CLI_ENABLE));
  EXPECT_TRUE(eqls("enabled", CLI_ENABLE));
  EXPECT_FALSE(eqls("disable", CLI_ENABLE));

  EXPECT_TRUE(eqls("wpa", CLI_WPA2));
  EXPECT_TRUE(eqls("wpa2", CLI_WPA2));
  EXPECT_TRUE(eqls("-wpa", CLI_WPA2));
  EXPECT_TRUE(eqls("-wpa2", CLI_WPA2));
  EXPECT_FALSE(eqls("-wpa3", CLI_WPA2));
}

TEST(FunctionsKeywordTest, EqlsStringOverloadMatchesLikeTheCharPointerOverload) {
  EXPECT_TRUE(eqls(String("enabled"), CLI_ENABLE));
  EXPECT_FALSE(eqls(String("disabled"), CLI_ENABLE));
}

TEST(FunctionsKeywordTest, EscapeDoublesBackslashesAndDoubleQuotes) {
  String input    = String("a") + BACKSLASH + "b" + DOUBLEQUOTES + "c";
  String expected = String("a") + BACKSLASH + BACKSLASH + "b" + BACKSLASH + DOUBLEQUOTES + "c";

  EXPECT_EQ(escape(input), expected);
}

TEST(FunctionsKeywordTest, B2sConvertsABooleanToItsWord) {
  EXPECT_EQ(b2s(true), "true");
  EXPECT_EQ(b2s(false), "false");
}

TEST(FunctionsKeywordTest, B2aConvertsABooleanToAnAsterixOrASpace) {
  EXPECT_EQ(b2a(true), String(ASTERIX));
  EXPECT_EQ(b2a(false), String(SPACE));
}

TEST(FunctionsKeywordTest, S2bParsesTrueCaseInsensitively) {
  EXPECT_TRUE(s2b("true"));
  EXPECT_TRUE(s2b("TRUE"));
  EXPECT_FALSE(s2b("false"));
  EXPECT_FALSE(s2b("nonsense"));
}

// ===== MAC, IP and colour parsing ===== //

TEST(FunctionsMacTest, StrToMacParsesAValidAddress) {
  uint8_t mac[6];

  ASSERT_TRUE(strToMac("AA:BB:CC:DD:EE:FF", mac));
  EXPECT_EQ(macToStr(mac), "aa:bb:cc:dd:ee:ff");
}

TEST(FunctionsMacTest, StrToMacRejectsTheWrongLength) {
  uint8_t mac[6];

  EXPECT_FALSE(strToMac("AA:BB:CC", mac));
}

TEST(FunctionsMacTest, StrToMacRejectsNonHexDigitsWithoutWriting) {
  uint8_t mac[6];

  for (const char* str : { "zz:zz:zz:zz:zz:zz", "AA:BB:CC:DD:EE:FG", "not-a-number" }) {
    setMac(mac, 1, 2, 3, 4, 5, 6);
    EXPECT_FALSE(strToMac(str, mac)) << str;
    EXPECT_EQ(macToStr(mac), "01:02:03:04:05:06") << str;
  }
}

TEST(FunctionsMacTest, MacToStrFormatsLowercaseWithColonsAndLeadingZeros) {
  uint8_t mac[6];

  setMac(mac, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06);
  EXPECT_EQ(macToStr(mac), "01:02:03:04:05:06");
}

TEST(FunctionsMacTest, StrToIpParsesAValidAddress) {
  uint8_t ip[4];

  ASSERT_TRUE(strToIP("192.168.4.1", ip));
  EXPECT_EQ(ip[0], 192);
  EXPECT_EQ(ip[1], 168);
  EXPECT_EQ(ip[2], 4);
  EXPECT_EQ(ip[3], 1);
}

TEST(FunctionsMacTest, StrToIpRejectsAnOutOfRangeOctet) {
  uint8_t ip[4];

  EXPECT_FALSE(strToIP("192.168.4.999", ip));
}

TEST(FunctionsMacTest, StrToIpRejectsTheWrongSegmentCount) {
  uint8_t ip[4];

  // No dots at all: every digit lands in the first segment, which is then
  // far out of the 0-255 range.
  EXPECT_FALSE(strToIP("192168111", ip));
}

TEST(FunctionsMacTest, StrToIpParsesTheLimitsOfAnOctet) {
  uint8_t ip[4];

  ASSERT_TRUE(strToIP("0.255.001.10", ip));
  EXPECT_EQ(ipToStr(ip), "0.255.1.10");
}

TEST(FunctionsMacTest, StrToIpRejectsAnInvalidAddressWithoutWriting) {
  uint8_t ip[4] = { 1, 2, 3, 4 };

  for (const char* str : {
         "", "bogus", "1.2.3", "1.2.3.4.5", "1.2.3.", ".1.2.3", "1..2.3", "1.2.3.4.", "1.2.3.256",
         "1.2.3.-1", "1.2.3.+1", "1.2.3.4a", "1.2.3. 4", "1.2.3.0004"
       }) {
    EXPECT_FALSE(strToIP(str, ip)) << str;
    EXPECT_EQ(ipToStr(ip), "1.2.3.4") << str;
  }
}

TEST(FunctionsMacTest, StrToColorParsesAValidHexColorAfterStrippingPunctuation) {
  uint8_t color[3];

  strToColor("#1A2B3C", color);
  EXPECT_EQ(color[0], 0x1A);
  EXPECT_EQ(color[1], 0x2B);
  EXPECT_EQ(color[2], 0x3C);
}

TEST(FunctionsMacTest, StrToColorLeavesTheBufferUntouchedOnTheWrongLength) {
  uint8_t color[3] = { 1, 2, 3 };

  strToColor("12345", color);  // 5 characters, no punctuation to strip
  EXPECT_EQ(color[0], 1);
  EXPECT_EQ(color[1], 2);
  EXPECT_EQ(color[2], 3);
}

TEST(FunctionsMacTest, BytesToStrFormatsLowercaseHexWithColons) {
  uint8_t bytes[3] = { 0x00, 0xAB, 0xFF };

  EXPECT_EQ(bytesToStr(bytes, 3), "00:ab:ff");
}

TEST(FunctionsMacTest, MacBroadcastDetectsOnlyTheBroadcastAddress) {
  uint8_t mac[6];

  setMac(mac, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF);
  EXPECT_TRUE(macBroadcast(mac));

  setMac(mac, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE);
  EXPECT_FALSE(macBroadcast(mac));
}

TEST(FunctionsMacTest, MacValidIsFalseOnlyForTheAllZeroAddress) {
  uint8_t mac[6];

  setMac(mac, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
  EXPECT_FALSE(macValid(mac));

  setMac(mac, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01);
  EXPECT_TRUE(macValid(mac));
}

TEST(FunctionsMacTest, MacMulticastDetectsAKnownMulticastPrefix) {
  uint8_t mac[6];

  // IPv4 multicast prefix, see the table in functions.h.
  setMac(mac, 0x01, 0x00, 0x5E, 0x00, 0x00, 0x01);
  EXPECT_TRUE(macMulticast(mac));

  setMac(mac, 0x02, 0x00, 0x5E, 0x00, 0x00, 0x01);
  EXPECT_FALSE(macMulticast(mac));
}

// ===== Vendor search ===== //

TEST(FunctionsVendorTest, SearchVendorReturnsTheVendorOfTheFirstTableEntry) {
  uint8_t mac[6];

  // The first entry of oui.h's data_macs/data_vendors at the time of
  // writing this test: 00:00:00 maps to the literal string "00:00:00".
  setMac(mac, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00);
  EXPECT_EQ(searchVendor(mac), "00:00:00");
}

TEST(FunctionsVendorTest, SearchVendorReturnsTheVendorOfTheLastTableEntry) {
  uint8_t mac[6];

  // The last entry of oui.h's data_macs/data_vendors at the time of
  // writing this test: FC:FF:AA maps to "IeeeRegi".
  setMac(mac, 0xFC, 0xFF, 0xAA, 0x00, 0x00, 0x00);
  EXPECT_EQ(searchVendor(mac), "IeeeRegi");
}

TEST(FunctionsVendorTest, SearchVendorReturnsAnEmptyStringForAnUnknownPrefix) {
  uint8_t mac[6];

  // 12:34:56 is absent from oui.h's data_macs at the time of writing this
  // test.
  setMac(mac, 0x12, 0x34, 0x56, 0x00, 0x00, 0x00);
  EXPECT_EQ(searchVendor(mac), "");
}

// ===== Text alignment ===== //

TEST(FunctionsAlignTest, CenterPadsBothSidesAndTruncatesToTheGivenWidth) {
  EXPECT_EQ(center("hi", 6), "  hi  ");
  EXPECT_EQ(center("hello world", 5), "hello");
}

TEST(FunctionsAlignTest, LeftPadsOnTheRightAndTruncatesToTheGivenWidth) {
  EXPECT_EQ(left("hi", 5), "hi   ");
  EXPECT_EQ(left("hello world", 5), "hello");
}

TEST(FunctionsAlignTest, RightPadsOnTheLeftAndTruncatesToTheGivenWidth) {
  EXPECT_EQ(right("hi", 5), "   hi");
  EXPECT_EQ(right("hello world", 5), "hello");
}

TEST(FunctionsAlignTest, LeftRightPlacesBothStringsAndPadsBetweenThem) {
  EXPECT_EQ(leftRight("ab", "cd", 6), "ab  cd");
  EXPECT_EQ(leftRight("ab", "hello world", 5), "abhel");
}

// ===== File helpers (LittleFS-backed) ===== //

TEST(FunctionsFileTest, WriteAndReadFileRoundTripTheContent) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  String written = "hello world";

  ASSERT_TRUE(writeFile("/roundtrip.txt", written));

  String read;
  ASSERT_TRUE(readFile("/roundtrip.txt", read));
  EXPECT_EQ(read, "hello world");

  LittleFS.end();
}

TEST(FunctionsFileTest, ReadFileFailsOnAMissingFile) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  String read;
  EXPECT_FALSE(readFile("/never_written.txt", read));

  LittleFS.end();
}

TEST(FunctionsFileTest, AppendFileAddsToTheExistingContent) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  String first = "abc";

  ASSERT_TRUE(writeFile("/append.txt", first));

  String second = "def";
  ASSERT_TRUE(appendFile("/append.txt", second));

  String read;
  ASSERT_TRUE(readFile("/append.txt", read));
  EXPECT_EQ(read, "abcdef");

  LittleFS.end();
}

TEST(FunctionsFileTest, CopyFileDuplicatesTheContentUnderTheNewPath) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  String written = "xyz";

  ASSERT_TRUE(writeFile("/src.txt", written));
  ASSERT_TRUE(copyFile("/src.txt", "/dst.txt"));

  String read;
  ASSERT_TRUE(readFile("/dst.txt", read));
  EXPECT_EQ(read, "xyz");

  LittleFS.end();
}

TEST(FunctionsFileTest, CopyFileFailsWhenTheSourceIsMissing) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  EXPECT_FALSE(copyFile("/missing.txt", "/dst.txt"));

  LittleFS.end();
}

TEST(FunctionsFileTest, RenameFileMovesTheContentToTheNewPath) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  String written = "abc";

  ASSERT_TRUE(writeFile("/old.txt", written));
  ASSERT_TRUE(renameFile("/old.txt", "/new.txt"));

  EXPECT_FALSE(LittleFS.exists("/old.txt"));

  String read;
  ASSERT_TRUE(readFile("/new.txt", read));
  EXPECT_EQ(read, "abc");

  LittleFS.end();
}

TEST(FunctionsFileTest, RenameFileFailsWhenTheSourceIsMissing) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  EXPECT_FALSE(renameFile("/missing.txt", "/new.txt"));

  LittleFS.end();
}

TEST(FunctionsFileTest, RemoveFileDeletesIt) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  String written = "abc";

  ASSERT_TRUE(writeFile("/doomed.txt", written));
  ASSERT_TRUE(removeFile("/doomed.txt"));
  EXPECT_FALSE(LittleFS.exists("/doomed.txt"));

  LittleFS.end();
}

TEST(FunctionsFileTest, CheckFileOnlyWritesTheDefaultContentWhenMissing) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  checkFile("/checked.txt", "default");

  String read;
  ASSERT_TRUE(readFile("/checked.txt", read));
  EXPECT_EQ(read, "default");

  checkFile("/checked.txt", "changed");
  read = "";
  ASSERT_TRUE(readFile("/checked.txt", read));
  EXPECT_EQ(read, "default");

  LittleFS.end();
}

TEST(FunctionsFileTest, RemoveLinesDropsTheGivenLineRange) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  String written = "a\nb\nc\n";

  ASSERT_TRUE(writeFile("/lines.txt", written));
  ASSERT_TRUE(removeLines("/lines.txt", 1, 1));

  String read;
  ASSERT_TRUE(readFile("/lines.txt", read));
  EXPECT_EQ(read, "a\nc\n");

  LittleFS.end();
}

TEST(FunctionsFileTest, ReplaceLineOverwritesOnlyTheGivenLine) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  String written = "aaa\nbbb\nccc\n";

  ASSERT_TRUE(writeFile("/lines2.txt", written));

  String replacement = "XXX";
  ASSERT_TRUE(replaceLine("/lines2.txt", 1, replacement));

  String read;
  ASSERT_TRUE(readFile("/lines2.txt", read));
  EXPECT_EQ(read, String("aaa\nXXX") + CARRIAGERETURN + NEWLINE + "ccc\n");

  LittleFS.end();
}

TEST(FunctionsFileTest, ParseJSONFileAndSaveJSONFileRoundTripAnObject) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  DynamicJsonBuffer writeBuffer;
  JsonObject& written = writeBuffer.createObject();

  written["a"] = 1;
  written["b"] = "two";
  saveJSONFile("/object.json", written);

  DynamicJsonBuffer readBuffer;
  JsonObject& read = parseJSONFile("/object.json", readBuffer);

  ASSERT_TRUE(read.success());
  EXPECT_EQ(static_cast<int>(read["a"]), 1);
  EXPECT_STREQ(read["b"].as<const char*>(), "two");

  LittleFS.end();
}

TEST(FunctionsFileTest, ParseJSONFileAndSaveJSONFileRoundTripAnArray) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  DynamicJsonBuffer writeBuffer;
  JsonArray& written = writeBuffer.createArray();

  written.add(1);
  written.add(2);
  written.add(3);
  saveJSONFile("/array.json", written);

  DynamicJsonBuffer readBuffer;
  JsonArray& read = parseJSONFile("/array.json", readBuffer);

  ASSERT_TRUE(read.success());
  ASSERT_EQ(read.size(), 3u);
  EXPECT_EQ(static_cast<int>(read[0]), 1);
  EXPECT_EQ(static_cast<int>(read[1]), 2);
  EXPECT_EQ(static_cast<int>(read[2]), 3);

  LittleFS.end();
}

TEST(FunctionsFileTest, ParseJSONFileFallsBackToAnEmptyObjectForAMissingFile) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  DynamicJsonBuffer readBuffer;
  JsonVariant read = parseJSONFile("/missing.json", readBuffer);

  EXPECT_TRUE(read.success());

  LittleFS.end();
}

TEST(FunctionsFileTest, ProgmemToSpiffsCopiesDataIntoAFile) {
  LITTLEFS_MOCK_DECLARE(64, 8, 512, "");
  ASSERT_TRUE(LittleFS.begin());

  static const char data[] PROGMEM = "progmem data";

  ASSERT_TRUE(progmemToSpiffs(data, strlen_P(data), "/progmem.txt"));

  String read;
  ASSERT_TRUE(readFile("/progmem.txt", read));
  EXPECT_EQ(read, "progmem data");

  LittleFS.end();
}

// ===== WiFi (compile-only) ===== //

// setWifiChannel() and setOutputPower() drive the real SDK, stood in by
// tests/firmware/support/user_interface.h's wifi_set_channel()/
// system_phy_set_max_tpw(), already linked into arduino_host via
// support.cpp. There is nothing else to assert: the point of this test is
// that it compiles and links.
TEST(FunctionsWifiTest, SetWifiChannelAndSetOutputPowerAreCallable) {
  setWifiChannel(6, false);
  setOutputPower(10.0f);
}
