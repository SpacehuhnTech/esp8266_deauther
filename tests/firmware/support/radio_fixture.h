// Fixture and helpers shared by the `radio_tests` sources. Every test starts
// from default settings, empty target lists, an empty filesystem, a stopped
// scan and reset fakes. All SSIDs and MAC addresses are made up.
#pragma once

#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <littlefs_mock.h>

#include "Accesspoints.h"
#include "Names.h"
#include "SSIDs.h"
#include "Stations.h"
#include "radio_fakes.h"
#include "radio_globals.h"
#include "settings.h"

extern Accesspoints accesspoints;
extern Stations stations;
extern Names names;
extern SSIDs ssids;
extern uint32_t currentTime;
extern uint8_t wifi_channel;

using Mac = std::vector<uint8_t>;

// Lets a failed assertion show a String, instead of its conversion to bool.
inline void PrintTo(const String& text, std::ostream* out) {
  *out << '"' << text.c_str() << '"';
}

const Mac BROADCAST_MAC = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };

// A made-up unicast MAC address ending in `n`.
inline Mac macOf(uint8_t n) {
  return { 0x00, 0xaa, 0xbb, 0xcc, 0xdd, n };
}

inline String macText(uint8_t n) {
  char buf[18];

  snprintf(buf, sizeof(buf), "00:aa:bb:cc:dd:%02x", n);
  return String(buf);
}

// Adds a network to the fake WiFi's scan results and returns its index.
inline uint8_t addNetwork(const char* ssid, uint8_t mac, int channel, int rssi = -50,
                          uint8_t encryption = ENC_TYPE_CCMP) {
  FakeNetwork network;

  network.ssid = ssid;
  memcpy(network.bssid, macOf(mac).data(), 6);
  network.channel    = channel;
  network.rssi       = rssi;
  network.encryption = encryption;

  WiFi.networks.push_back(network);
  return WiFi.networks.size() - 1;
}

// Adds a network and lists it as a scanned access point.
inline uint8_t addAccesspoint(const char* ssid, uint8_t mac, int channel, int rssi = -50,
                              uint8_t encryption = ENC_TYPE_CCMP) {
  const uint8_t id = addNetwork(ssid, mac, channel, rssi, encryption);

  accesspoints.add(id, false);
  return id;
}

// Adds a station of the access point with network index `apID`.
inline void addStation(uint8_t mac, uint8_t apID, uint8_t channel) {
  Mac bytes = macOf(mac);

  wifi_channel = channel;
  stations.add(bytes.data(), apID);
}

class RadioTest : public ::testing::Test {
  protected:
    void SetUp() override {
      fs.reset(new LittleFSMock(64 * 1024, 8 * 1024, 512));
      ASSERT_TRUE(LittleFS.begin());
      Serial.begin(115200);

      settings::reset();
      if (scan.isScanning()) scan.stop();
      // New lists rather than removeAll(): this also resets their flags, such
      // as `changed`. The old items are leaked.
      accesspoints = Accesspoints();
      stations     = Stations();
      names        = Names();
      ssids        = SSIDs();

      fake::reset();
      wifi_channel = 1;
      currentTime  = 100000;
    }

    void TearDown() override {
      LittleFS.end();
      fs.reset();
    }

    std::unique_ptr<LittleFSMock> fs;
};
