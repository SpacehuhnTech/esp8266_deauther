#include <gtest/gtest.h>

#include "ESP8266WiFi.h"
#include "Stations.h"

extern uint32_t currentTime;
extern uint8_t wifi_channel;
extern Accesspoints accesspoints;
extern Names names;

namespace {

String macBytesToStr(int n) {
  char buf[18];

  snprintf(buf, sizeof(buf), "00:aa:bb:cc:dd:%02x", n);
  return String(buf);
}

void fillMac(uint8_t* mac, int n) {
  strToMac(macBytesToStr(n), mac);
}

void resetAccesspoints() {
  accesspoints.removeAll();
}

void resetNames() {
  names.removeAll();
}

}  // namespace

// ===== add ===== //

TEST(StationsAddTest, AddCreatesANewStationWithPacketCountOne) {
  Stations stations;
  uint8_t mac[6];

  fillMac(mac, 1);
  currentTime = 1000;
  wifi_channel = 6;

  stations.add(mac, 0);

  ASSERT_EQ(stations.count(), 1);
  EXPECT_EQ(*stations.getPkts(0), 1u);
  EXPECT_EQ(*stations.getTime(0), 1000u);
  EXPECT_EQ(stations.getCh(0), 6);
  EXPECT_EQ(stations.getMacStr(0), macBytesToStr(1));
}

TEST(StationsAddTest, AddingTheSameMacAgainIncrementsPktsAndUpdatesTime) {
  Stations stations;
  uint8_t mac[6];

  fillMac(mac, 1);
  currentTime = 1000;
  stations.add(mac, 0);

  currentTime = 2000;
  stations.add(mac, 0);

  ASSERT_EQ(stations.count(), 1);
  EXPECT_EQ(*stations.getPkts(0), 2u);
  EXPECT_EQ(*stations.getTime(0), 2000u);
}

// ===== last-seen time ===== //

TEST(StationsTimeStrTest, UnderOneSecond) {
  Stations stations;
  uint8_t mac[6];

  fillMac(mac, 1);
  currentTime = 1000;
  stations.add(mac, 0);

  currentTime = 1500; // 500ms later
  EXPECT_EQ(stations.getTimeStr(0), "<1sec");
}

TEST(StationsTimeStrTest, UnderOneMinute) {
  Stations stations;
  uint8_t mac[6];

  fillMac(mac, 1);
  currentTime = 0;
  stations.add(mac, 0);

  currentTime = 30000; // 30 seconds later
  EXPECT_EQ(stations.getTimeStr(0), "<1min");
}

TEST(StationsTimeStrTest, SeveralMinutes) {
  Stations stations;
  uint8_t mac[6];

  fillMac(mac, 1);
  currentTime = 0;
  stations.add(mac, 0);

  currentTime = 5 * 60000; // 5 minutes later
  EXPECT_EQ(stations.getTimeStr(0), "5min");
}

TEST(StationsTimeStrTest, OverOneHour) {
  Stations stations;
  uint8_t mac[6];

  fillMac(mac, 1);
  currentTime = 0;
  stations.add(mac, 0);

  currentTime = 90 * 60000; // 90 minutes later
  EXPECT_EQ(stations.getTimeStr(0), ">1h");
}

// ===== both sort orders ===== //

TEST(StationsSortTest, SortOrdersByPacketCountDescending) {
  Stations stations;
  uint8_t mac1[6], mac2[6], mac3[6];

  fillMac(mac1, 1);
  fillMac(mac2, 2);
  fillMac(mac3, 3);

  currentTime = 0;
  stations.add(mac1, 0); // 1 packet
  stations.add(mac2, 0);
  stations.add(mac2, 0); // 2 packets
  stations.add(mac3, 0);
  stations.add(mac3, 0);
  stations.add(mac3, 0); // 3 packets

  stations.sort();

  ASSERT_EQ(stations.count(), 3);
  EXPECT_EQ(*stations.getPkts(0), 3u);
  EXPECT_EQ(*stations.getPkts(1), 2u);
  EXPECT_EQ(*stations.getPkts(2), 1u);
}

TEST(StationsSortTest, SortAfterChannelOrdersAscending) {
  Stations stations;
  uint8_t mac1[6], mac2[6], mac3[6];

  fillMac(mac1, 1);
  fillMac(mac2, 2);
  fillMac(mac3, 3);

  currentTime = 0;

  wifi_channel = 11;
  stations.add(mac1, 0);

  wifi_channel = 1;
  stations.add(mac2, 0);

  wifi_channel = 6;
  stations.add(mac3, 0);

  stations.sortAfterChannel();

  ASSERT_EQ(stations.count(), 3);
  EXPECT_EQ(stations.getCh(0), 1);
  EXPECT_EQ(stations.getCh(1), 6);
  EXPECT_EQ(stations.getCh(2), 11);
}

// ===== the 60-item limit ===== //

TEST(StationsLimitTest, AddingBeyondTheLimitRemovesAStationToMakeRoom) {
  Stations stations;

  currentTime = 1000;

  for (int i = 0; i < STATION_LIST_SIZE; i++) {
    uint8_t mac[6];

    fillMac(mac, i);
    currentTime += 1;
    stations.add(mac, 0);
  }
  ASSERT_EQ(stations.count(), STATION_LIST_SIZE);

  uint8_t overflowMac[6];

  fillMac(overflowMac, STATION_LIST_SIZE);
  currentTime += 1;
  stations.add(overflowMac, 0);

  EXPECT_EQ(stations.count(), STATION_LIST_SIZE);
}

// ===== the link to access points and names ===== //

TEST(StationsLinkTest, GetApStrReturnsTheLinkedAccessPointsSsid) {
  resetAccesspoints();

  WiFi.networks.clear();

  FakeNetwork network;

  network.ssid = "HomeWiFi";
  WiFi.networks.push_back(network);

  accesspoints.add(0, false);

  Stations stations;
  uint8_t mac[6];

  fillMac(mac, 1);
  currentTime = 0;
  stations.add(mac, 0); // 0 is the WiFi scan id, matching accesspoints.add's id

  ASSERT_EQ(stations.count(), 1);
  EXPECT_GE(stations.getAP(0), 0);
  EXPECT_EQ(stations.getAPStr(0), "HomeWiFi");

  resetAccesspoints();
}

TEST(StationsLinkTest, GetNameStrAndHasNameReflectTheNamesList) {
  resetNames();

  Stations stations;
  uint8_t mac[6];

  fillMac(mac, 1);
  currentTime = 0;
  stations.add(mac, 0);

  EXPECT_FALSE(stations.hasName(0));
  EXPECT_EQ(stations.getNameStr(0), "");

  names.add(macBytesToStr(1), "my-device", String(), 1, false, false);

  EXPECT_TRUE(stations.hasName(0));
  EXPECT_EQ(stations.getNameStr(0), "my-device");

  resetNames();
}

// ===== select and remove by SSID ===== //

TEST(StationsSelectBySsidTest, SelectAndDeselectMatchCaseInsensitively) {
  resetAccesspoints();

  WiFi.networks.clear();

  FakeNetwork network;

  network.ssid = "OfficeWiFi";
  WiFi.networks.push_back(network);

  accesspoints.add(0, false);

  Stations stations;
  uint8_t mac[6];

  fillMac(mac, 1);
  currentTime = 0;
  stations.add(mac, 0);

  stations.select(String("officewifi"));
  EXPECT_TRUE(stations.getSelected(0));

  stations.deselect(String("OFFICEWIFI"));
  EXPECT_FALSE(stations.getSelected(0));

  resetAccesspoints();
}

TEST(StationsRemoveBySsidTest, RemoveDropsTheStationLinkedToTheSsid) {
  resetAccesspoints();

  WiFi.networks.clear();

  FakeNetwork guestNetwork;

  guestNetwork.ssid = "GuestWiFi";
  WiFi.networks.push_back(guestNetwork);

  FakeNetwork otherNetwork;

  otherNetwork.ssid = "OtherWiFi";
  WiFi.networks.push_back(otherNetwork);

  accesspoints.add(0, false);
  accesspoints.add(1, false);

  Stations stations;
  uint8_t macA[6], macB[6];

  fillMac(macA, 1);
  fillMac(macB, 2);
  currentTime = 0;
  stations.add(macA, 0); // linked to GuestWiFi
  stations.add(macB, 1); // linked to OtherWiFi

  stations.remove(String("GuestWiFi"));

  ASSERT_EQ(stations.count(), 1);
  EXPECT_EQ(stations.getMacStr(0), macBytesToStr(2));

  resetAccesspoints();
}

// ===== remove the oldest station ===== //

// Stations::removeOldest() used to keep the entry with the *greatest* time
// (the newest), removing the oldest's neighbours instead of the oldest
// station itself. Fixed by #40: the station with the smallest time (the
// actual oldest) is now the one removed.
TEST(StationsRemoveOldestTest, RemoveOldestRemovesTheStationWithTheSmallestTime) {
  Stations stations;
  uint8_t mac1[6], mac2[6], mac3[6];

  fillMac(mac1, 1);
  fillMac(mac2, 2);
  fillMac(mac3, 3);

  currentTime = 100;
  stations.add(mac1, 0); // oldest

  currentTime = 200;
  stations.add(mac2, 0);

  currentTime = 300;
  stations.add(mac3, 0); // newest

  stations.removeOldest();

  ASSERT_EQ(stations.count(), 2);
  EXPECT_EQ(stations.getMacStr(0), macBytesToStr(2));
  EXPECT_EQ(stations.getMacStr(1), macBytesToStr(3));
}

// ===== remove adjacent stations by ssid ===== //

// Every station linked to the ssid is removed, even when they are adjacent.
TEST(StationsRemoveBySsidTest, RemoveBySsidDoesNotSkipAdjacentMatches) {
  resetAccesspoints();

  WiFi.networks.clear();

  FakeNetwork network;

  network.ssid = "GuestWiFi";
  WiFi.networks.push_back(network);

  accesspoints.add(0, false);

  Stations stations;
  uint8_t macA[6], macB[6], macC[6];

  fillMac(macA, 1);
  fillMac(macB, 2);
  fillMac(macC, 3);
  currentTime = 0;
  stations.add(macA, 0);
  stations.add(macB, 0);
  stations.add(macC, 0);

  stations.remove(String("GuestWiFi"));

  EXPECT_EQ(stations.count(), 0);

  resetAccesspoints();
}
