#include <unity.h>

#include "config.h"
#include "gestures.h"
#include "orientation.h"

void setUp() {}
void tearDown() {}

// --- Orientation ---

// The sensor is rotated: the top of the screen is on its -X, +Y faces outwards.
static const Vec3 UP = {-1, 0, 0};
static const Vec3 OUT = {0, 1, 0};
static const Vec3 RIGHT = cross(UP, OUT);

static Calibration testCalibration() {
  Calibration c;
  TEST_ASSERT_TRUE(makeCalibration(UP, OUT, c));
  return c;
}

static Pose poseFor(Vec3 sensor) { return classifyPose(toScreenAxes(testCalibration(), sensor)); }

void test_right_turn_increases_mode() {
  // Each turn of the cube to the right raises the next side: top, left, bottom, right.
  TEST_ASSERT_EQUAL(FACE_1, poseFor(UP));
  TEST_ASSERT_EQUAL(FACE_2, poseFor(RIGHT * -1));
  TEST_ASSERT_EQUAL(FACE_3, poseFor(UP * -1));
  TEST_ASSERT_EQUAL(FACE_4, poseFor(RIGHT));
}

void test_screen_up_and_down() {
  TEST_ASSERT_EQUAL(SCREEN_UP, poseFor(OUT));
  TEST_ASSERT_EQUAL(SCREEN_DOWN, poseFor(OUT * -1));
}

void test_image_rotation_compensates_turn() {
  TEST_ASSERT_EQUAL(0, rotationForFace(FACE_1));
  TEST_ASSERT_EQUAL(3, rotationForFace(FACE_2));
  TEST_ASSERT_EQUAL(2, rotationForFace(FACE_3));
  TEST_ASSERT_EQUAL(1, rotationForFace(FACE_4));
}

void test_image_axes_follow_face() {
  // On any face "up" stays at the top in image axes.
  const Vec3 ups[] = {{0, 1, 0}, {-1, 0, 0}, {0, -1, 0}, {1, 0, 0}};
  for (int i = 0; i < 4; i++) {
    Vec3 up = toImageAxes((Pose)(FACE_1 + i), ups[i]);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0, up.x);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1, up.y);
  }
  // The cube on face 2 is turned slightly right: "up" moves left, as on face 1.
  TEST_ASSERT_TRUE(toImageAxes(FACE_1, {-0.3f, 0.95f, 0}).x < 0);
  TEST_ASSERT_TRUE(toImageAxes(FACE_2, {-0.95f, -0.3f, 0}).x < 0);
}

void test_diagonal_and_motion_are_not_a_pose() {
  TEST_ASSERT_EQUAL(POSE_NONE, classifyPose({0.707f, 0.707f, 0}));
  TEST_ASSERT_EQUAL(POSE_NONE, classifyPose({0, 1.6f, 0}));
  TEST_ASSERT_EQUAL(POSE_NONE, classifyPose({0, 0.2f, 0}));
}

void test_small_tilt_keeps_face() { TEST_ASSERT_EQUAL(FACE_1, classifyPose({0.2f, 0.92f, 0.34f})); }

void test_calibration_fixes_small_tilt() {
  Calibration c;
  TEST_ASSERT_TRUE(makeCalibration({0.97f, -0.21f, -0.17f}, {0, 0, 1}, c));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0, dot(c.up, c.out));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1, length(c.up));
}

void test_bad_calibration_is_rejected() {
  Calibration c;
  TEST_ASSERT_FALSE(makeCalibration({1, 0, 0}, {1, 0, 0}, c));    // the cube was not turned
  TEST_ASSERT_FALSE(makeCalibration({1, 0, 0}, {-1, 0, 0}, c));
  TEST_ASSERT_FALSE(makeCalibration({0, 0, 0}, {0, 0, 1}, c));    // the sensor is silent
}

void test_pose_needs_hold_time() {
  PoseFilter f;
  TEST_ASSERT_FALSE(f.update(FACE_2, 1000));
  TEST_ASSERT_FALSE(f.update(FACE_2, 1000 + POSE_HOLD_MS - 1));
  TEST_ASSERT_TRUE(f.update(FACE_2, 1000 + POSE_HOLD_MS));
  TEST_ASSERT_EQUAL(FACE_2, f.stable);
  TEST_ASSERT_FALSE(f.update(FACE_2, 5000));
}

void test_interruption_restarts_hold() {
  PoseFilter f;
  f.update(FACE_1, 0);
  f.update(FACE_1, POSE_HOLD_MS);
  f.update(FACE_2, 1000);
  f.update(POSE_NONE, 1300);
  TEST_ASSERT_FALSE(f.update(FACE_2, 1301));
  TEST_ASSERT_FALSE(f.update(FACE_2, 1000 + POSE_HOLD_MS));
  TEST_ASSERT_EQUAL(FACE_1, f.stable);
  TEST_ASSERT_TRUE(f.update(FACE_2, 1301 + POSE_HOLD_MS));
}

void test_hold_survives_millis_overflow() {
  PoseFilter f;
  f.update(FACE_3, 0xFFFFFF00u);
  TEST_ASSERT_TRUE(f.update(FACE_3, 0xFFFFFF00u + POSE_HOLD_MS));
}

// --- Gestures. A sample every 5 ms, as on the board ---

struct Player {
  GestureDetector detector;
  uint32_t now = 0;
  int count[4] = {0, 0, 0, 0};

  void step(Vec3 motion) {
    now += 5;
    count[detector.update(Vec3{0, 1, 0} + motion, now)]++;
  }
  void quiet(int ms) {
    for (int t = 0; t < ms; t += 5) step({0.004f * (t % 2 ? 1 : -1), 0, 0});
  }
  // Decaying ringing of the case after a hit.
  void hit(float g) {
    for (int i = 0; i < 10; i++) {
      step({g, 0, 0});
      g *= -0.6f;
    }
  }
  void wave(float g, int periodMs, int ms) {
    for (int t = 0; t < ms; t += 5) step({g * sinf(6.2832f * t / periodMs), 0, 0});
  }
  void expect(int knock, int lift, int shake) {
    TEST_ASSERT_EQUAL_MESSAGE(knock, count[KNOCK], "knock");
    TEST_ASSERT_EQUAL_MESSAGE(lift, count[LIFT], "lift");
    TEST_ASSERT_EQUAL_MESSAGE(shake, count[SHAKE], "shake");
  }
};

void test_quiet_gives_no_gestures() {
  Player p;
  p.quiet(10000);
  p.expect(0, 0, 0);
}

void test_knock() {
  Player p;
  p.quiet(1000);
  p.hit(1.0f);
  p.quiet(1000);
  p.expect(1, 0, 0);
}

void test_strong_knock_is_not_lift_or_shake() {
  Player p;
  p.quiet(1000);
  p.hit(4.0f);
  p.quiet(1000);
  p.expect(1, 0, 0);
}

void test_weak_touch_is_ignored() {
  Player p;
  p.quiet(1000);
  p.hit(0.15f);
  p.quiet(1000);
  p.expect(0, 0, 0);
}

void test_lift_and_put_down_is_not_knock() {
  Player p;
  p.quiet(1000);
  p.wave(0.2f, 700, 1500);
  p.hit(1.5f);  // put on the table
  p.quiet(1000);
  p.expect(0, 1, 0);
}

void test_shake() {
  Player p;
  p.quiet(1000);
  p.wave(1.8f, 220, 1200);
  p.quiet(1000);
  TEST_ASSERT_EQUAL(1, p.count[SHAKE]);
  TEST_ASSERT_EQUAL(0, p.count[KNOCK]);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_right_turn_increases_mode);
  RUN_TEST(test_screen_up_and_down);
  RUN_TEST(test_image_rotation_compensates_turn);
  RUN_TEST(test_image_axes_follow_face);
  RUN_TEST(test_diagonal_and_motion_are_not_a_pose);
  RUN_TEST(test_small_tilt_keeps_face);
  RUN_TEST(test_calibration_fixes_small_tilt);
  RUN_TEST(test_bad_calibration_is_rejected);
  RUN_TEST(test_pose_needs_hold_time);
  RUN_TEST(test_interruption_restarts_hold);
  RUN_TEST(test_hold_survives_millis_overflow);
  RUN_TEST(test_quiet_gives_no_gestures);
  RUN_TEST(test_knock);
  RUN_TEST(test_strong_knock_is_not_lift_or_shake);
  RUN_TEST(test_weak_touch_is_ignored);
  RUN_TEST(test_lift_and_put_down_is_not_knock);
  RUN_TEST(test_shake);
  return UNITY_END();
}
