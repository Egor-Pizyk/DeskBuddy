#include <unity.h>

#include "focus_timer.h"

void setUp() {}
void tearDown() {}

void test_starts_when_placed() {
  FocusTimer t;
  TEST_ASSERT_FALSE(t.running);
  t.setOnFace(true, 1000);
  TEST_ASSERT_TRUE(t.running);
  t.update(4000);
  TEST_ASSERT_EQUAL_UINT32(FOCUS_MS - 3000, t.leftMs);
}

void test_pauses_when_removed_and_continues() {
  FocusTimer t;
  t.setOnFace(true, 0);
  t.setOnFace(false, 5000);  // time before it was taken off counts without a separate update()
  TEST_ASSERT_FALSE(t.running);
  t.update(60000);
  TEST_ASSERT_EQUAL_UINT32(FOCUS_MS - 5000, t.leftMs);
  t.setOnFace(true, 100000);
  t.update(101000);
  TEST_ASSERT_EQUAL_UINT32(FOCUS_MS - 6000, t.leftMs);
}

void test_button_a_pauses_and_continues() {
  FocusTimer t;
  t.setOnFace(true, 0);
  t.toggle(2000);
  t.setOnFace(true, 9000);  // the cube just stands there: this does not clear the pause
  t.update(10000);
  TEST_ASSERT_FALSE(t.running);
  TEST_ASSERT_EQUAL_UINT32(FOCUS_MS - 2000, t.leftMs);
  t.toggle(20000);
  t.update(21000);
  TEST_ASSERT_EQUAL_UINT32(FOCUS_MS - 3000, t.leftMs);
}

void test_button_a_does_nothing_off_face() {
  FocusTimer t;
  t.toggle(0);
  TEST_ASSERT_FALSE(t.running);
}

void test_button_b_resets_and_stops() {
  FocusTimer t;
  t.setOnFace(true, 0);
  t.update(5000);
  t.reset();
  t.update(9000);
  TEST_ASSERT_FALSE(t.running);
  TEST_ASSERT_EQUAL_UINT32(FOCUS_MS, t.leftMs);
  t.toggle(10000);
  t.update(11000);
  TEST_ASSERT_EQUAL_UINT32(FOCUS_MS - 1000, t.leftMs);
}

void test_finishes_once() {
  FocusTimer t;
  t.setOnFace(true, 0);
  TEST_ASSERT_FALSE(t.update(FOCUS_MS - 1));
  TEST_ASSERT_TRUE(t.update(FOCUS_MS));
  TEST_ASSERT_FALSE(t.update(FOCUS_MS + 1));
  TEST_ASSERT_TRUE(t.finished);
  TEST_ASSERT_EQUAL_UINT32(0, t.leftMs);
  TEST_ASSERT_EQUAL_UINT32(FOCUS_MS, t.finishedAt);
}

void test_new_countdown_after_finish() {
  FocusTimer a;
  a.setOnFace(true, 0);
  a.update(FOCUS_MS);
  a.toggle(FOCUS_MS + 1000);  // with the button
  TEST_ASSERT_TRUE(a.running);
  TEST_ASSERT_EQUAL_UINT32(FOCUS_MS, a.leftMs);

  FocusTimer b;
  b.setOnFace(true, 0);
  b.update(FOCUS_MS);
  b.setOnFace(false, FOCUS_MS + 1000);
  TEST_ASSERT_TRUE(b.finished);
  b.setOnFace(true, FOCUS_MS + 5000);  // placed on the face again
  TEST_ASSERT_FALSE(b.finished);
  TEST_ASSERT_EQUAL_UINT32(FOCUS_MS, b.leftMs);
}

void test_survives_millis_overflow() {
  FocusTimer t;
  t.setOnFace(true, 0xFFFFFF00u);
  t.update(0xFFFFFF00u + 1000);
  TEST_ASSERT_EQUAL_UINT32(FOCUS_MS - 1000, t.leftMs);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_when_placed);
  RUN_TEST(test_pauses_when_removed_and_continues);
  RUN_TEST(test_button_a_pauses_and_continues);
  RUN_TEST(test_button_a_does_nothing_off_face);
  RUN_TEST(test_button_b_resets_and_stops);
  RUN_TEST(test_finishes_once);
  RUN_TEST(test_new_countdown_after_finish);
  RUN_TEST(test_survives_millis_overflow);
  return UNITY_END();
}
