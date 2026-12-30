// The wifi namespace, with its web server, DNS server and mDNS faked. The
// namespace keeps its state, so every test starts with begin(), which sets all
// of it from the default settings. The setters are private: they are reached
// through startNewAP() and observed through softAP() and printStatus().
#include <map>
#include <string>

#include <DNSServer.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>

#include "radio_fixture.h"
#include "src/ArduinoJson-v5.13.5/ArduinoJson.h"
#include "wifi.h"

extern bool progmemToSpiffs(const char* adr, int len, String path);

// A second copy of the web files, to compare what is served with them.
namespace webfiles {
#include "webfiles.h"
}

namespace wifi {
  extern ESP8266WebServer server;
  extern DNSServer dns;
}  // namespace wifi

namespace {

#define WEB_FILE(name) std::string(webfiles::name, sizeof(webfiles::name))

struct Page {
  const char* uri;
  std::string content;
  const char* type;
};

std::vector<Page> pages() {
  return {
    { "/", WEB_FILE(indexhtml), "text/html" },
    { "/index.html", WEB_FILE(indexhtml), "text/html" },
    { "/scan.html", WEB_FILE(scanhtml), "text/html" },
    { "/info.html", WEB_FILE(infohtml), "text/html" },
    { "/ssids.html", WEB_FILE(ssidshtml), "text/html" },
    { "/attack.html", WEB_FILE(attackhtml), "text/html" },
    { "/settings.html", WEB_FILE(settingshtml), "text/html" },
    { "/style.css", WEB_FILE(stylecss), "text/css" },
    { "/js/ssids.js", WEB_FILE(ssidsjs), "application/javascript" },
    { "/js/site.js", WEB_FILE(sitejs), "application/javascript" },
    { "/js/attack.js", WEB_FILE(attackjs), "application/javascript" },
    { "/js/scan.js", WEB_FILE(scanjs), "application/javascript" },
    { "/js/settings.js", WEB_FILE(settingsjs), "application/javascript" }
  };
}

std::map<std::string, std::string> languages() {
  return {
    { "cn", WEB_FILE(cnlang) },     { "cs", WEB_FILE(cslang) },   { "da", WEB_FILE(dalang) },
    { "de", WEB_FILE(delang) },     { "en", WEB_FILE(enlang) },   { "es", WEB_FILE(eslang) },
    { "fi", WEB_FILE(filang) },     { "fr", WEB_FILE(frlang) },   { "hu", WEB_FILE(hulang) },
    { "in", WEB_FILE(inlang) },     { "it", WEB_FILE(itlang) },   { "ja", WEB_FILE(jalang) },
    { "ko", WEB_FILE(kolang) },     { "nl", WEB_FILE(nllang) },   { "pl", WEB_FILE(pllang) },
    { "ptbr", WEB_FILE(ptbrlang) }, { "ro", WEB_FILE(rolang) },   { "ru", WEB_FILE(rulang) },
    { "th", WEB_FILE(thlang) },     { "tlh", WEB_FILE(tlhlang) }, { "uk", WEB_FILE(uklang) }
  };
}

void changeWebSettings(const std::function<void(web_settings_t&)>& change) {
  web_settings_t web = settings::getWebSettings();

  change(web);
  settings::setWebSettings(web);
}

void setLanguage(const char* lang) {
  changeWebSettings([lang](web_settings_t& web) {
    memset(web.lang, 0, sizeof(web.lang));
    strncpy(web.lang, lang, sizeof(web.lang) - 1);
  });
}

void writeContent(const char* path, const char* content) {
  File file = LittleFS.open(path, "w");

  ASSERT_TRUE(file) << path;
  file.print(content);
  file.close();
}

bool contains(const std::string& text, const std::string& part) {
  return text.find(part) != std::string::npos;
}

std::string status() {
  testing::internal::CaptureStdout();
  wifi::printStatus();
  return testing::internal::GetCapturedStdout();
}

// An AP with valid values everywhere, for the test to change one of.
void startAPWith(const String& path, const String& ssid, const String& password, uint8_t channel = 1) {
  wifi::startNewAP(path, ssid, password, channel, false, false);
}

String repeated(char c, int count) {
  String text;

  for (int i = 0; i < count; i++) text += c;
  return text;
}

class WifiTest : public RadioTest {
  protected:
    void SetUp() override {
      RadioTest::SetUp();

      // room for the copies of the web files
      LittleFS.end();
      fs.reset();  // the old mock must go before the new one is set up
      fs.reset(new LittleFSMock(1024 * 1024, 8 * 1024, 512));
      ASSERT_TRUE(LittleFS.begin());

      wifi::begin();
      fake::reset();
    }

    FakeResponse request(const char* uri, const std::map<std::string, std::string>& args = {}) {
      return wifi::server.request(uri, args);
    }
};

}  // namespace

// ===== begin ===== //

TEST_F(WifiTest, BeginLeavesTheRadioOff) {
  wifi::startAP();
  fake::reset();

  wifi::begin();

  EXPECT_EQ(wifi::getMode(), "OFF");
  EXPECT_EQ(WiFi.modes, std::vector<WiFiMode_t>({ WIFI_OFF }));
  EXPECT_EQ(fake::radio.opmodes, std::vector<uint8_t>({ STATION_MODE }));
  EXPECT_TRUE(WiFi.softAPs.empty());
}

TEST_F(WifiTest, BeginSetsTheMacAddresses) {
  wifi::begin();

  const wifi_settings_t& saved = settings::getWifiSettings();

  ASSERT_EQ(fake::radio.macs.size(), 2u);
  EXPECT_EQ(fake::radio.macs[0].interface, STATION_IF);
  EXPECT_EQ(fake::radio.macs[0].mac, Mac(saved.mac_st, saved.mac_st + 6));
  EXPECT_EQ(fake::radio.macs[1].interface, SOFTAP_IF);
  EXPECT_EQ(fake::radio.macs[1].mac, Mac(saved.mac_ap, saved.mac_ap + 6));
}

TEST_F(WifiTest, BeginTakesTheAccessPointFromTheSettings) {
  wifi::startAP();

  ASSERT_EQ(WiFi.softAPs.size(), 1u);
  EXPECT_EQ(WiFi.softAPs[0].ssid, "pwned");
  EXPECT_EQ(WiFi.softAPs[0].password, "deauther");
  EXPECT_EQ(WiFi.softAPs[0].channel, 1);
  EXPECT_FALSE(WiFi.softAPs[0].hidden);
  EXPECT_TRUE(contains(status(), "Path: '/web'"));
}

TEST_F(WifiTest, BeginDoesNotCopyTheWebFilesByDefault) {
  EXPECT_FALSE(LittleFS.exists("/web/index.html.gz"));
}

TEST_F(WifiTest, BeginCopiesTheMissingWebFilesWithSpiffs) {
  changeWebSettings([](web_settings_t& web) { web.use_spiffs = true; });
  writeContent("/web/style.css.gz", "mine");

  wifi::begin();

  EXPECT_TRUE(LittleFS.exists("/web/index.html.gz"));
  EXPECT_TRUE(LittleFS.exists("/web/js/site.js.gz"));
  EXPECT_TRUE(LittleFS.exists("/web/lang/en.lang.gz"));
  EXPECT_EQ(LittleFS.open("/web/style.css.gz", "r").size(), 4u);
}

// ===== startAP ===== //

TEST_F(WifiTest, StartApStartsTheAccessPointAndItsServers) {
  wifi::startAP();

  EXPECT_EQ(wifi::getMode(), "AP");
  ASSERT_EQ(WiFi.softAPConfigs.size(), 1u);
  EXPECT_EQ(WiFi.softAPConfigs[0].ip[0], 192);
  EXPECT_EQ(WiFi.softAPConfigs[0].ip[3], 1);
  EXPECT_EQ(WiFi.softAPConfigs[0].netmask[2], 255);
  EXPECT_EQ(WiFi.softAPConfigs[0].netmask[3], 0);
  EXPECT_EQ(wifi::dns.errorReplyCode, DNSReplyCode::NoError);
  EXPECT_EQ(wifi::dns.starts, 1);
  EXPECT_EQ(wifi::dns.port, 53);
  EXPECT_EQ(wifi::dns.domain, "*");
  EXPECT_EQ(MDNS.names, std::vector<String>({ "deauth.me" }));
  EXPECT_EQ(wifi::server.begins, 1);
}

TEST_F(WifiTest, StartNewApUsesItsArguments) {
  wifi::startNewAP("/other", "fake net", "password123", 11, true, false);

  ASSERT_EQ(WiFi.softAPs.size(), 1u);
  EXPECT_EQ(WiFi.softAPs[0].ssid, "fake net");
  EXPECT_EQ(WiFi.softAPs[0].password, "password123");
  EXPECT_EQ(WiFi.softAPs[0].channel, 11);
  EXPECT_TRUE(WiFi.softAPs[0].hidden);
  EXPECT_TRUE(contains(status(), "Path: '/other'"));
}

TEST_F(WifiTest, PrintStatusShowsEveryAccessPointSetting) {
  wifi::startNewAP("/web", "fake net", "password123", 6, true, true);

  const std::string output = status();

  EXPECT_TRUE(contains(output, "[WiFi] Path: '/web', Mode: 'AP', SSID: 'fake net', password: 'password123', "
                               "channel: '6', hidden: true, captive-portal: true"))
    << output;
}

// ===== validation ===== //

TEST_F(WifiTest, APathGetsALeadingSlash) {
  startAPWith("files", "fake net", "password123");

  EXPECT_TRUE(contains(status(), "Path: '/files'"));
}

TEST_F(WifiTest, APathLongerThan32CharactersIsRejected) {
  const String longest = "/" + repeated('p', 31);

  startAPWith(longest, "fake net", "password123");
  EXPECT_TRUE(contains(status(), std::string("Path: '") + longest.c_str() + "'"));

  startAPWith("/" + repeated('q', 32), "fake net", "password123");
  EXPECT_TRUE(contains(status(), std::string("Path: '") + longest.c_str() + "'"));
}

TEST_F(WifiTest, AnSsidLongerThan32CharactersIsRejected) {
  startAPWith("/web", repeated('s', 32), "password123");
  EXPECT_EQ(WiFi.softAPs.back().ssid, repeated('s', 32));

  startAPWith("/web", repeated('t', 33), "password123");
  EXPECT_EQ(WiFi.softAPs.back().ssid, repeated('s', 32));
}

TEST_F(WifiTest, APasswordOutsideEightTo64CharactersIsRejected) {
  startAPWith("/web", "fake net", repeated('a', 8));
  EXPECT_EQ(WiFi.softAPs.back().password, repeated('a', 8));

  startAPWith("/web", "fake net", repeated('b', 7));
  EXPECT_EQ(WiFi.softAPs.back().password, repeated('a', 8));

  startAPWith("/web", "fake net", repeated('c', 65));
  EXPECT_EQ(WiFi.softAPs.back().password, repeated('a', 8));

  startAPWith("/web", "fake net", repeated('d', 64));
  EXPECT_EQ(WiFi.softAPs.back().password, repeated('d', 64));
}

TEST_F(WifiTest, AChannelOutsideOneTo14IsRejected) {
  startAPWith("/web", "fake net", "password123", 14);
  EXPECT_EQ(WiFi.softAPs.back().channel, 14);

  startAPWith("/web", "fake net", "password123", 0);
  EXPECT_EQ(WiFi.softAPs.back().channel, 14);

  startAPWith("/web", "fake net", "password123", 15);
  EXPECT_EQ(WiFi.softAPs.back().channel, 14);
}

// ===== stopAP / resumeAP ===== //

TEST_F(WifiTest, StopApStopsARunningAccessPoint) {
  wifi::startAP();
  fake::radio = fake::Radio();

  wifi::stopAP();

  EXPECT_EQ(wifi::getMode(), "ST");
  EXPECT_EQ(fake::radio.promiscuous, std::vector<bool>({ false }));
  EXPECT_EQ(WiFi.persistentCalls, std::vector<bool>({ false }));
  EXPECT_EQ(WiFi.disconnects, std::vector<bool>({ true }));
  EXPECT_EQ(fake::radio.opmodes, std::vector<uint8_t>({ STATION_MODE }));
}

TEST_F(WifiTest, StopApDoesNothingWithoutAnAccessPoint) {
  wifi::stopAP();

  EXPECT_EQ(wifi::getMode(), "OFF");
  EXPECT_TRUE(WiFi.disconnects.empty());
}

TEST_F(WifiTest, ResumeApRestartsTheAccessPoint) {
  wifi::startAP();
  wifi::stopAP();

  wifi::resumeAP();

  EXPECT_EQ(wifi::getMode(), "AP");
  EXPECT_EQ(WiFi.softAPs.size(), 2u);
  EXPECT_EQ(WiFi.softAPConfigs.size(), 2u);
  EXPECT_FALSE(fake::radio.promiscuous.back());
}

TEST_F(WifiTest, ResumeApDoesNothingWhenTheAccessPointRuns) {
  wifi::startAP();

  wifi::resumeAP();

  EXPECT_EQ(WiFi.softAPs.size(), 1u);
}

// ===== update ===== //

TEST_F(WifiTest, UpdateDoesNothingWhileOff) {
  wifi::update();

  EXPECT_EQ(wifi::server.handled, 0);
  EXPECT_EQ(wifi::dns.processed, 0);
}

TEST_F(WifiTest, UpdateHandlesTheClients) {
  wifi::startAP();

  wifi::update();
  wifi::stopAP();
  wifi::update();

  EXPECT_EQ(wifi::server.handled, 2);
  EXPECT_EQ(wifi::dns.processed, 2);
}

TEST_F(WifiTest, UpdateDoesNothingWhileScanning) {
  wifi::startAP();
  scan.start(SCAN_MODE_SNIFFER, 0, SCAN_MODE_OFF, 0, false, 1);

  wifi::update();

  EXPECT_EQ(wifi::server.handled, 0);
  EXPECT_EQ(wifi::dns.processed, 0);
  scan.stop();
}

// ===== /run and /attack.json ===== //

TEST_F(WifiTest, RunAnswersOkAndExecutesTheCommand) {
  wifi::startAP();

  const FakeResponse response = request("/run", { { "cmd", "scan aps" } });

  EXPECT_EQ(response.code, 200);
  EXPECT_EQ(response.type, "text/plain");
  EXPECT_EQ(response.body, " OK");
  EXPECT_EQ(fake::cliInputs, std::vector<String>({ "scan aps" }));
}

TEST_F(WifiTest, AttackJsonIsTheAttackStatus) {
  wifi::startAP();

  const FakeResponse response = request("/attack.json");

  EXPECT_EQ(response.code, 200);
  EXPECT_EQ(response.body, attack.getStatusJSON().c_str());
}

// str() writes past its buffer, and on the host that leaves a 16-character
// string such as "application/json" without its final zero.
TEST_F(WifiTest, AJsonAnswerHasTheJsonContentType) {
  GTEST_SKIP() << "Known bug #67";

  writeContent("/data.json", "{}");
  wifi::startAP();

  EXPECT_EQ(request("/attack.json").type, "application/json");
  EXPECT_EQ(request("/lang/en.lang").type, "application/json");
  EXPECT_EQ(request("/data.json").type, "application/json");
}

// ===== /list ===== //

TEST_F(WifiTest, ListWithoutADirectoryIsAnError) {
  wifi::startAP();

  const FakeResponse response = request("/list");

  EXPECT_EQ(response.code, 500);
  EXPECT_EQ(response.body, "BAD ARGS");
}

TEST_F(WifiTest, ListAnswersTheFileNamesAsJson) {
  GTEST_SKIP() << "Known bug #146";

  writeContent("/web/a.txt", "a");
  writeContent("/web/b.txt", "b");
  wifi::startAP();

  const FakeResponse response = request("/list", { { "dir", "/web" } });
  DynamicJsonBuffer buffer;

  EXPECT_EQ(response.code, 200);
  EXPECT_EQ(response.type, "application/json");
  EXPECT_TRUE(buffer.parse(response.body.c_str()).success()) << response.body;
  EXPECT_TRUE(contains(response.body, "\"a.txt\""));
  EXPECT_TRUE(contains(response.body, "\"b.txt\""));
}

// ===== web files from PROGMEM ===== //

TEST_F(WifiTest, ServesEveryPageFromProgmem) {
  wifi::startAP();

  for (const Page& page : pages()) {
    const FakeResponse response = request(page.uri);

    SCOPED_TRACE(page.uri);
    EXPECT_EQ(response.code, 200);
    EXPECT_EQ(response.type, page.type);
    EXPECT_TRUE(response.fromProgmem);
    EXPECT_TRUE(response.body == page.content);
    EXPECT_EQ(response.headers.at("Content-Encoding"), "gzip");
    EXPECT_EQ(response.headers.at("Cache-Control"), "max-age=3600");
  }
}

TEST_F(WifiTest, ServesEveryLanguageFileFromProgmem) {
  wifi::startAP();

  for (const auto& language : languages()) {
    const std::string uri       = "/lang/" + language.first + ".lang";
    const FakeResponse response = request(uri.c_str());

    SCOPED_TRACE(uri);
    EXPECT_EQ(response.code, 200);
    EXPECT_TRUE(response.body == language.second);
  }
}

TEST_F(WifiTest, TheDefaultLanguageFollowsTheSetting) {
  wifi::startAP();

  for (const auto& language : languages()) {
    // the setting holds two characters
    if (language.first.size() > 2) continue;
    setLanguage(language.first.c_str());

    const FakeResponse response = request("/lang/default.lang");

    SCOPED_TRACE(language.first);
    EXPECT_EQ(response.code, 200);
    EXPECT_TRUE(response.fromProgmem);
    EXPECT_TRUE(response.body == language.second);
  }
}

TEST_F(WifiTest, AnUnknownDefaultLanguageIsReadFromLittleFS) {
  writeContent("/web/lang/xx.lang", "{}");
  setLanguage("xx");
  wifi::startAP();

  const FakeResponse response = request("/lang/default.lang");

  EXPECT_EQ(response.code, 200);
  EXPECT_EQ(response.body, "{}");
}

// ===== web files from LittleFS ===== //

TEST_F(WifiTest, ServesTheCopiedWebFilesWithSpiffs) {
  changeWebSettings([](web_settings_t& web) { web.use_spiffs = true; });
  wifi::begin();
  wifi::startAP();

  EXPECT_EQ(wifi::server.handlers.count("/index.html"), 0u);

  for (const Page& page : pages()) {
    const FakeResponse response = request(page.uri);

    SCOPED_TRACE(page.uri);
    EXPECT_EQ(response.code, 200);
    EXPECT_EQ(response.type, page.type);
    EXPECT_FALSE(response.fromProgmem);
    EXPECT_TRUE(response.body == page.content);
    EXPECT_EQ(response.headers.at("Content-Encoding"), "gzip");
  }
}

TEST_F(WifiTest, TheDefaultLanguageIsReadFromLittleFSWithSpiffs) {
  changeWebSettings([](web_settings_t& web) { web.use_spiffs = true; });
  wifi::begin();
  wifi::startAP();
  setLanguage("de");

  const FakeResponse response = request("/lang/default.lang");

  EXPECT_EQ(response.code, 200);
  EXPECT_FALSE(response.fromProgmem);
  EXPECT_TRUE(response.body == languages().at("de"));
}

// ===== file serving ===== //

TEST_F(WifiTest, ServesAFileByItsPath) {
  writeContent("/data.json", "[1]");
  wifi::startAP();

  const FakeResponse response = request("/data.json");

  EXPECT_EQ(response.code, 200);
  EXPECT_EQ(response.body, "[1]");
  EXPECT_EQ(response.headers.count("Content-Encoding"), 0u);
}

TEST_F(WifiTest, ADirectoryIsItsIndex) {
  writeContent("/sub/index.html", "index of sub");
  wifi::startAP();

  EXPECT_EQ(request("/sub/").body, "index of sub");
}

TEST_F(WifiTest, FallsBackToTheCompressedFile) {
  writeContent("/a.css.gz", "root gz");
  writeContent("/web/a.css", "web plain");
  wifi::startAP();

  const FakeResponse response = request("/a.css");

  EXPECT_EQ(response.body, "root gz");
  EXPECT_EQ(response.type, "text/css");
  EXPECT_EQ(response.headers.at("Content-Encoding"), "gzip");
}

TEST_F(WifiTest, FallsBackToTheAccessPointPath) {
  writeContent("/web/a.css", "web plain");
  writeContent("/web/b.css.gz", "web gz");
  writeContent("/other/a.css", "other plain");
  wifi::startAP();

  EXPECT_EQ(request("/a.css").body, "web plain");
  EXPECT_EQ(request("/b.css").body, "web gz");

  startAPWith("/other", "fake net", "password123");
  EXPECT_EQ(request("/a.css").body, "other plain");
}

TEST_F(WifiTest, TheContentTypeFollowsTheExtension) {
  const std::map<std::string, std::string> types = {
    { "htm", "text/html" },          { "html", "text/html" },        { "css", "text/css" },
    { "js", "application/javascript" },                              { "png", "image/png" },
    { "gif", "image/gif" },          { "jpg", "image/jpeg" },        { "ico", "image/x-icon" },
    { "xml", "text/xml" },           { "pdf", "application/x-pdf" }, { "zip", "application/x-zip" },
    { "txt", "text/plain" },         { "bin", "text/plain" }
  };

  wifi::startAP();

  for (const auto& type : types) {
    const std::string path = "/file." + type.first;

    writeContent(path.c_str(), "x");

    SCOPED_TRACE(path);
    EXPECT_EQ(request(path.c_str()).type, type.second.c_str());
  }
}

TEST_F(WifiTest, ACompressedFileRequestedDirectlyKeepsItsType) {
  writeContent("/web/a.css.gz", "gz");
  writeContent("/web/a.bin.gz", "gz");
  wifi::startAP();

  EXPECT_EQ(request("/a.css.gz").type, "text/css");
  EXPECT_EQ(request("/a.bin.gz").type, "text/plain");
}

TEST_F(WifiTest, ADownloadIsAnOctetStream) {
  writeContent("/web/a.css", "plain");
  wifi::startAP();

  const FakeResponse response = request("/a.css", { { "download", "true" } });

  EXPECT_EQ(response.type, "application/octet-stream");
  EXPECT_EQ(response.body, "plain");
}

// ===== not found / captive portal ===== //

TEST_F(WifiTest, AnUnknownPathIsNotFound) {
  wifi::startAP();

  const FakeResponse response = request("/nothing");

  EXPECT_EQ(response.code, 404);
  EXPECT_EQ(response.type, "text/plain");
  EXPECT_EQ(response.body, "ERROR 404 File Not Found");
}

TEST_F(WifiTest, TheCaptivePortalAnswersUnknownPathsWithTheIndex) {
  changeWebSettings([](web_settings_t& web) { web.captive_portal = true; });
  wifi::begin();
  wifi::startAP();

  const FakeResponse response = request("/nothing");

  EXPECT_EQ(response.code, 200);
  EXPECT_EQ(response.type, "text/html");
  EXPECT_TRUE(response.body == WEB_FILE(indexhtml));
}

TEST_F(WifiTest, StartNewApCanEnableTheCaptivePortal) {
  GTEST_SKIP() << "Known bug #151";

  wifi::startNewAP("/web", "fake net", "password123", 1, false, true);

  EXPECT_EQ(request("/nothing").code, 200);
}
