#include <unity.h>

#include "battery.h"
#include "button_pair.h"

void setUp() {}
void tearDown() {}

void test_percent_curve() {
  TEST_ASSERT_EQUAL(0, batteryPercent(3000));
  TEST_ASSERT_EQUAL(0, batteryPercent(3300));
  TEST_ASSERT_EQUAL(10, batteryPercent(3690));
  TEST_ASSERT_EQUAL(55, batteryPercent(3855));
  TEST_ASSERT_EQUAL(100, batteryPercent(4150));
  TEST_ASSERT_EQUAL(100, batteryPercent(4250));
  for (int mv = 3000; mv < 4300; mv++) TEST_ASSERT_TRUE(batteryPercent(mv) <= batteryPercent(mv + 1));
}

static void feed(BatteryMonitor &b, uint32_t mv) {
  for (int i = 0; i < 100; i++) b.update(mv);
}

void test_low_with_margin() {
  BatteryMonitor b;
  feed(b, 3720);
  TEST_ASSERT_EQUAL(BATTERY_NORMAL, b.state);
  feed(b, 3685);
  TEST_ASSERT_EQUAL(BATTERY_LOW, b.state);
  feed(b, 3700);  // 12 %: still asking to be charged
  TEST_ASSERT_EQUAL(BATTERY_LOW, b.state);
  feed(b, 3730);
  TEST_ASSERT_EQUAL(BATTERY_NORMAL, b.state);
}

void test_full_with_margin() {
  BatteryMonitor b;
  feed(b, 4140);
  TEST_ASSERT_EQUAL(BATTERY_NORMAL, b.state);
  feed(b, 4180);
  TEST_ASSERT_EQUAL(BATTERY_FULL, b.state);
  feed(b, 4130);
  TEST_ASSERT_EQUAL(BATTERY_FULL, b.state);
  feed(b, 4050);
  TEST_ASSERT_EQUAL(BATTERY_NORMAL, b.state);
}

void test_short_dip_is_ignored() {
  BatteryMonitor b;
  feed(b, 3780);
  TEST_ASSERT_FALSE(b.update(3500));
  TEST_ASSERT_EQUAL(BATTERY_NORMAL, b.state);
}

void test_no_battery_is_not_low() {
  BatteryMonitor b;
  feed(b, 100);
  TEST_ASSERT_EQUAL(BATTERY_NONE, b.state);
  feed(b, 3600);
  TEST_ASSERT_EQUAL(BATTERY_LOW, b.state);
  TEST_ASSERT_TRUE(b.update(0));
  TEST_ASSERT_EQUAL(BATTERY_NONE, b.state);
}

void test_critical() {
  BatteryMonitor b;
  TEST_ASSERT_FALSE(b.critical());
  feed(b, 3350);
  TEST_ASSERT_FALSE(b.critical());
  b.update(3000);  // short dip
  TEST_ASSERT_FALSE(b.critical());
  feed(b, 3250);
  TEST_ASSERT_TRUE(b.critical());
  feed(b, 0);  // no battery: do not fall asleep
  TEST_ASSERT_FALSE(b.critical());
}

// --- Two buttons ---

struct Hands {
  ButtonPair pair;
  uint32_t now = 1000;
  int count[5] = {0, 0, 0, 0, 0};
  void hold(bool a, bool b, int ms) {
    for (int i = 0; i < ms; i++) count[pair.update(a, b, now++)]++;
  }
  void expect(int a, int b, int both) {
    TEST_ASSERT_EQUAL(a, count[PRESS_A]);
    TEST_ASSERT_EQUAL(b, count[PRESS_B]);
    TEST_ASSERT_EQUAL(both, count[PRESS_BOTH]);
  }
};

void test_single_press() {
  Hands h;
  h.hold(true, false, 60);  // quick
  h.hold(false, false, 50);
  h.expect(1, 0, 0);
  h.hold(false, true, 2000);  // a long press fires once
  h.hold(false, false, 50);
  h.expect(1, 1, 0);
}

void test_both_do_not_trigger_singles() {
  Hands h;
  h.hold(true, false, 40);  // the second button is always slightly later
  h.hold(true, true, 200);
  h.hold(false, true, 30);
  h.hold(false, false, 50);
  h.expect(0, 0, 1);
}

void test_medium_both_is_ignored() {
  Hands h;
  h.hold(true, true, BOTH_SHORT_MS + 100);
  TEST_ASSERT_TRUE(h.pair.longProgress(h.now) > 0);
  h.hold(false, false, 50);
  h.expect(0, 0, 0);
  TEST_ASSERT_EQUAL(0, h.count[PRESS_BOTH_LONG]);
}

void test_long_both_fires_once() {
  Hands h;
  h.hold(true, true, BOTH_LONG_MS * 3);
  h.hold(false, true, 100);
  h.hold(false, false, 50);
  h.expect(0, 0, 0);
  TEST_ASSERT_EQUAL(1, h.count[PRESS_BOTH_LONG]);
}

void test_one_released_early_is_not_long() {
  Hands h;
  h.hold(true, true, 1500);
  h.hold(true, false, 5000);
  h.hold(false, false, 50);
  h.expect(0, 0, 0);
  TEST_ASSERT_EQUAL(0, h.count[PRESS_BOTH_LONG]);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_percent_curve);
  RUN_TEST(test_low_with_margin);
  RUN_TEST(test_full_with_margin);
  RUN_TEST(test_short_dip_is_ignored);
  RUN_TEST(test_no_battery_is_not_low);
  RUN_TEST(test_critical);
  RUN_TEST(test_single_press);
  RUN_TEST(test_both_do_not_trigger_singles);
  RUN_TEST(test_medium_both_is_ignored);
  RUN_TEST(test_long_both_fires_once);
  RUN_TEST(test_one_released_early_is_not_long);
  return UNITY_END();
}
