#include <unity.h>
#include "netlist.h"

void setUp() {}
void tearDown() {}

static NetList two() {
  NetList l;
  netlistUpsert(l, "Home", "password1");
  netlistUpsert(l, "Office", "password2");
  return l;
}

void test_json_roundtrip() {
  NetList l = two();
  l.allowOpen = true;
  NetList r;
  TEST_ASSERT_TRUE(netlistFromJson(netlistToJson(l), r));
  TEST_ASSERT_EQUAL(2, r.nets.size());
  TEST_ASSERT_EQUAL_STRING("Office", r.nets[1].ssid.c_str());
  TEST_ASSERT_EQUAL_STRING("password2", r.nets[1].pass.c_str());
  TEST_ASSERT_TRUE(r.allowOpen);
}

void test_json_corrupt_or_empty() {
  NetList r = two();
  TEST_ASSERT_FALSE(netlistFromJson("", r));
  TEST_ASSERT_EQUAL(0, r.nets.size());
  TEST_ASSERT_FALSE(r.allowOpen);  // open networks only when the user turns them on
  r = two();
  TEST_ASSERT_FALSE(netlistFromJson("{\"nets\":[{\"s\":", r));
  TEST_ASSERT_EQUAL(0, r.nets.size());
}

void test_upsert_rules() {
  NetList l = two();
  TEST_ASSERT_EQUAL(Upsert::Updated, netlistUpsert(l, "Home", "newpassword"));
  TEST_ASSERT_EQUAL_STRING("newpassword", l.nets[0].pass.c_str());
  TEST_ASSERT_EQUAL(2, l.nets.size());
  TEST_ASSERT_EQUAL(Upsert::Invalid, netlistUpsert(l, "", "password"));
  TEST_ASSERT_EQUAL(Upsert::Invalid, netlistUpsert(l, std::string(33, 'a'), "password"));
  TEST_ASSERT_EQUAL(Upsert::Invalid, netlistUpsert(l, "X", "short"));
  TEST_ASSERT_EQUAL(Upsert::Invalid, netlistUpsert(l, "X", std::string(64, 'p')));
  TEST_ASSERT_EQUAL(Upsert::Added, netlistUpsert(l, "OpenCafe", ""));
}

void test_upsert_full() {
  NetList l;
  for (int i = 0; i < 8; i++) TEST_ASSERT_EQUAL(Upsert::Added, netlistUpsert(l, "N" + std::to_string(i), "password"));
  TEST_ASSERT_EQUAL(Upsert::Full, netlistUpsert(l, "N8", "password"));
  TEST_ASSERT_EQUAL(8, l.nets.size());
  TEST_ASSERT_EQUAL(Upsert::Updated, netlistUpsert(l, "N3", "otherpass"));
}

void test_remove() {
  NetList l = two();
  TEST_ASSERT_TRUE(netlistRemove(l, "Home"));
  TEST_ASSERT_FALSE(netlistRemove(l, "Home"));
  TEST_ASSERT_EQUAL(1, l.nets.size());
  TEST_ASSERT_EQUAL_STRING("Office", l.nets[0].ssid.c_str());
}

void test_choose_strongest_saved() {
  NetList l = two();
  std::vector<ScanEntry> scan = {{"Free", -40, true}, {"Home", -75, false}, {"Office", -60, false},
                                 {"Home", -55, false}, {"", -30, false}};
  Choice c = chooseNetwork(l, scan, {}, {}, 1000);
  TEST_ASSERT_EQUAL(3, c.scanIndex);  // the stronger Home access point beats Office
  TEST_ASSERT_EQUAL(0, c.savedIndex);
}

void test_choose_skips_tried_saved() {
  NetList l = two();
  std::vector<ScanEntry> scan = {{"Home", -50, false}, {"Office", -60, false}};
  Choice c = chooseNetwork(l, scan, {}, {"Home"}, 1000);
  TEST_ASSERT_EQUAL(1, c.scanIndex);
  TEST_ASSERT_EQUAL(1, c.savedIndex);
}

void test_choose_open_fallback() {
  NetList l = two();
  l.allowOpen = true;
  std::vector<ScanEntry> scan = {{"Locked", -40, false}, {"CafeA", -70, true}, {"CafeB", -50, true}, {"", -30, true}};
  Choice c = chooseNetwork(l, scan, {}, {}, 1000);
  TEST_ASSERT_EQUAL(2, c.scanIndex);  // strongest open, hidden one ignored
  TEST_ASSERT_EQUAL(-1, c.savedIndex);
  l.allowOpen = false;
  TEST_ASSERT_EQUAL(-1, chooseNetwork(l, scan, {}, {}, 1000).scanIndex);
}

void test_choose_bad_open_expires() {
  NetList l;
  l.allowOpen = true;
  std::vector<ScanEntry> scan = {{"CafeA", -70, true}, {"CafeB", -50, true}};
  std::vector<BadNet> bad = {{"CafeB", 2800}};
  TEST_ASSERT_EQUAL(0, chooseNetwork(l, scan, bad, {}, 1000).scanIndex);
  TEST_ASSERT_EQUAL(-1, chooseNetwork(l, scan, bad, {"CafeA"}, 1000).scanIndex);  // all tried or bad
  TEST_ASSERT_EQUAL(1, chooseNetwork(l, scan, bad, {}, 2800).scanIndex);           // expired
}

void test_choose_matches_curly_apostrophe() {
  NetList l;
  netlistUpsert(l, "Sam's iPhone", "password1");   // typed with a straight apostrophe
  std::vector<ScanEntry> scan = {{"Sam\xe2\x80\x99s iPhone", -50, false}};  // phone broadcasts U+2019
  Choice c = chooseNetwork(l, scan, {}, {}, 1000);
  TEST_ASSERT_EQUAL(0, c.scanIndex);
  TEST_ASSERT_EQUAL(0, c.savedIndex);
  TEST_ASSERT_TRUE(ssidMatches("Sam\xe2\x80\x98s", "Sam's"));
  TEST_ASSERT_FALSE(ssidMatches("Sams", "Sam's"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_json_roundtrip);
  RUN_TEST(test_json_corrupt_or_empty);
  RUN_TEST(test_upsert_rules);
  RUN_TEST(test_upsert_full);
  RUN_TEST(test_remove);
  RUN_TEST(test_choose_strongest_saved);
  RUN_TEST(test_choose_skips_tried_saved);
  RUN_TEST(test_choose_open_fallback);
  RUN_TEST(test_choose_bad_open_expires);
  RUN_TEST(test_choose_matches_curly_apostrophe);
  return UNITY_END();
}
