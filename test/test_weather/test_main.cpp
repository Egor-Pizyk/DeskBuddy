#include <unity.h>

#include "weather.h"

void setUp() {}
void tearDown() {}

void test_wmo_codes() {
  TEST_ASSERT_EQUAL(SKY_CLEAR, weatherKind(0));
  TEST_ASSERT_EQUAL(SKY_PARTLY, weatherKind(2));
  TEST_ASSERT_EQUAL(SKY_CLOUDY, weatherKind(3));
  TEST_ASSERT_EQUAL(SKY_FOG, weatherKind(48));
  TEST_ASSERT_EQUAL(SKY_RAIN, weatherKind(51));
  TEST_ASSERT_EQUAL(SKY_RAIN, weatherKind(65));
  TEST_ASSERT_EQUAL(SKY_SNOW, weatherKind(75));
  TEST_ASSERT_EQUAL(SKY_RAIN, weatherKind(82));
  TEST_ASSERT_EQUAL(SKY_SNOW, weatherKind(86));
  TEST_ASSERT_EQUAL(SKY_STORM, weatherKind(95));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_wmo_codes);
  return UNITY_END();
}
