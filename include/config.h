// All project pins and thresholds. No hardware numbers should appear in other files.
#pragma once
#include <stdint.h>

// --- ST7789 240x240 display, SPI without CS and MISO ---
// SCK is on GPIO6 and SDA on GPIO5, confirmed by the display's reply.
constexpr int PIN_LCD_SCK = 6;
constexpr int PIN_LCD_MOSI = 5;
constexpr int PIN_LCD_RST = 7;
constexpr int PIN_LCD_DC = 9;  // affects boot: do not pull to ground at startup
constexpr int PIN_LCD_BLK = 10;

constexpr bool LCD_HAS_BLK = true;  // false if BLK is not connected
constexpr uint32_t LCD_BLK_PWM_HZ = 5000;
constexpr uint32_t LCD_SPI_HZ = 40000000;  // lower to 20000000 if the picture is noisy
constexpr int LCD_SIZE = 240;
constexpr int LCD_MEMORY_HEIGHT = 320;  // controller memory is larger than the screen
constexpr int LCD_OFFSET_X = 0;
constexpr int LCD_OFFSET_Y = 0;
constexpr bool LCD_INVERT = true;      // flip if colours look like a negative
constexpr bool LCD_RGB_ORDER = true;   // flip if red and blue are swapped

// --- MPU-6050, I2C ---
constexpr int PIN_I2C_SDA = 20;
constexpr int PIN_I2C_SCL = 21;
constexpr int PIN_MPU_INT = 0;
constexpr uint8_t MPU_ADDRESS = 0x68;
constexpr uint32_t I2C_HZ = 400000;
constexpr int MPU_MAX_ERRORS = 5;              // this many errors in a row restart the sensor
constexpr uint32_t MPU_RETRY_MS = 1000;        // pause between restarts
constexpr uint32_t MPU_CHECK_MS = 2000;        // check that the sensor has not lost its settings
constexpr uint32_t MPU_WARNING_MS = 3000;      // silent for longer: show a warning on screen

// --- Buttons, short to GND ---
constexpr int PIN_BUTTON_A = 4;
constexpr int PIN_BUTTON_B = 3;
constexpr uint32_t DEBOUNCE_MS = 25;
constexpr uint32_t BOTH_WAIT_MS = 120;   // how long to wait for the second button
constexpr uint32_t BOTH_SHORT_MS = 800;  // longer than this is no longer a short press
constexpr uint32_t BOTH_LONG_MS = 3000;  // holding both starts calibration

// --- Battery through a 100k/100k divider ---
constexpr int PIN_BATTERY = 1;
constexpr int BATTERY_DIVIDER = 2;
constexpr int BATTERY_SAMPLES = 32;
constexpr uint32_t BATTERY_ABSENT_MV = 2500;  // below this the battery is considered absent
constexpr float BATTERY_CORRECTION = 1.0f;     // multimeter reading / robot reading
constexpr uint32_t BATTERY_PERIOD_MS = 1000;
constexpr float BATTERY_SMOOTHING = 0.1f;      // smoothing, about 10 seconds
constexpr int BATTERY_LOW_PERCENT = 10;        // ask to be charged
constexpr int BATTERY_LOW_EXIT = 14;           // stop asking above this
constexpr int BATTERY_FULL_EXIT = 95;          // stop showing "full" below this
constexpr uint32_t BATTERY_SHOW_MS = 4000;     // how long both buttons show the charge
constexpr uint32_t BATTERY_JOY_MS = 60000;     // happy after a full charge

// Approximate Li-Po curve. A percentage derived from voltage is always a rough estimate.
struct BatteryPoint {
  uint16_t mv;
  uint8_t percent;
};
constexpr BatteryPoint BATTERY_CURVE[] = {{3300, 0},  {3610, 5},  {3690, 10}, {3730, 20}, {3770, 30}, {3800, 40},
                                          {3840, 50}, {3870, 60}, {3950, 70}, {4020, 80}, {4110, 95}, {4150, 100}};
constexpr int BATTERY_CURVE_SIZE = sizeof(BATTERY_CURVE) / sizeof(BATTERY_CURVE[0]);

// --- Orientation ---
constexpr float POSE_AXIS_G = 0.8f;       // an axis points up if it reads at least this much (tilt up to 37°)
constexpr float POSE_GRAVITY_MIN = 0.8f;  // outside these limits the cube is being moved and the pose is unknown
constexpr float POSE_GRAVITY_MAX = 1.2f;
constexpr uint32_t POSE_HOLD_MS = 400;    // the pose must stay stable for this long

// --- Calibration ---
constexpr uint32_t CALIB_SETTLE_MS = 700;   // pause after the press so the cube settles
constexpr uint32_t CALIB_SAMPLE_MS = 1000;
constexpr uint32_t CALIB_TIMEOUT_MS = 60000;  // cancelled if no button is pressed, the old calibration stays
constexpr uint32_t CALIB_MESSAGE_MS = 1500;
constexpr float CALIB_MAX_RANGE_G = 0.08f;  // more than this: the cube was moved, repeat the measurement
constexpr float CALIB_MAX_DOT = 0.35f;      // how far from a right angle the two measurements may be

// --- Gestures. Acceleration in g, gravity excluded ---
constexpr float GRAVITY_TAU_MS = 300;    // smoothing for the gravity estimate
constexpr float ACTIVITY_TAU_MS = 60;    // how fast the motion estimate decays
constexpr float MOVE_G = 0.06f;          // more than this: the cube is moving
constexpr uint32_t MOVE_END_MS = 100;    // this much quiet ends a movement
constexpr uint32_t REST_MS = 300;        // this much quiet counts as rest
constexpr float KNOCK_G = 0.25f;         // a short jolt from rest, at least this strong
constexpr uint32_t LIFT_MS = 400;        // movement from rest longer than this: lifted
constexpr float SHAKE_G = 0.8f;          // swing strength for a shake
constexpr int SHAKE_SWINGS = 5;          // this many swings in alternating directions
constexpr uint32_t SHAKE_SWING_MIN_MS = 40;   // faster than this: ringing after a knock
constexpr uint32_t SHAKE_SWING_MAX_MS = 400;  // slower than this: not a shake
constexpr uint32_t SHAKE_PAUSE_MS = 1500;     // pause before the next shake

// --- Face ---
constexpr uint32_t FRAME_MS = 33;  // about 30 frames per second
constexpr uint32_t HAPPY_MS = 2000;
constexpr uint32_t SURPRISED_MS = 1200;
constexpr uint32_t SCARED_MS = 1500;
constexpr uint32_t DIZZY_MS = 3000;
constexpr uint32_t BLINK_MS = 180;
constexpr uint32_t BLINK_PAUSE_MIN_MS = 2000;
constexpr uint32_t BLINK_PAUSE_MAX_MS = 6000;
constexpr uint32_t GAZE_PAUSE_MIN_MS = 900;
constexpr uint32_t GAZE_PAUSE_MAX_MS = 3500;

// --- Focus timer ---
constexpr uint32_t FOCUS_MS = 25UL * 60 * 1000;
constexpr uint32_t FOCUS_ALERT_MS = 30000;  // how long the screen flashes when time is up
constexpr uint32_t FOCUS_BLINK_MS = 500;
constexpr uint32_t FOCUS_TEST_MS = 10000;   // the f key in Serial leaves this much time

// --- Network ---
constexpr char HOSTNAME[] = "deskbuddy";  // address deskbuddy.local
constexpr int WIFI_TX_POWER_QUARTER_DBM = 34;  // 34 / 4 = 8.5 dBm
constexpr uint32_t WIFI_RETRY_MS = 30000;
constexpr char TIME_ZONE[] = "EET-2EEST,M3.5.0/3,M10.5.0/4";  // Europe/Kyiv
constexpr char NTP_SERVER_1[] = "pool.ntp.org";
constexpr char NTP_SERVER_2[] = "time.google.com";
constexpr uint32_t HTTP_TIMEOUT_MS = 8000;

// --- Open-Meteo weather ---
constexpr float WEATHER_LATITUDE = 50.45f;
constexpr float WEATHER_LONGITUDE = 30.52f;
constexpr uint32_t WEATHER_PERIOD_MS = 15UL * 60 * 1000;
constexpr uint32_t WEATHER_RETRY_MS = 60UL * 1000;
constexpr uint32_t WEATHER_STALE_MS = 2UL * 60 * 60 * 1000;  // older data is not shown

// --- Window: sunrise and sunset until the weather provides them ---
constexpr int DEFAULT_SUNRISE_MIN = 7 * 60;
constexpr int DEFAULT_SUNSET_MIN = 19 * 60;

// --- Claude Code ---
constexpr int CLAUDE_MAX_SESSIONS = 8;
constexpr int CLAUDE_ID_LENGTH = 8;  // how many first characters of session_id are compared
// How long to show a state when the session sends no new messages.
constexpr uint32_t CLAUDE_DONE_MS = 5UL * 60 * 1000;
constexpr uint32_t CLAUDE_ERROR_MS = 10UL * 60 * 1000;
constexpr uint32_t CLAUDE_WORKING_MS = 30UL * 60 * 1000;
constexpr uint32_t CLAUDE_WAITING_MS = 2UL * 60 * 60 * 1000;
constexpr uint32_t LAMP_RAINBOW_MS = 60000;  // full colour cycle of the lamp

// --- Brightness and frame rate ---
constexpr int BRIGHTNESS_ACTIVE = 170;       // out of 255
constexpr int BRIGHTNESS_IDLE = 45;
constexpr uint32_t IDLE_AFTER_MS = 60000;    // time without motion or buttons before dimming
constexpr uint32_t FRAME_IDLE_MS = 50;       // 20 frames per second when nobody is around
constexpr uint32_t FRAME_STATIC_MS = 200;    // clock, weather and timer barely change

// --- Sleep ---
constexpr uint32_t SLEEP_FACE_DOWN_MS = 3000;
constexpr uint32_t SLEEP_MIN_AWAKE_MS = 15000;  // stay awake after power-up: a window for OTA
constexpr uint32_t SLEEP_CHECK_S = 60;          // self-check during sleep
constexpr uint32_t BATTERY_SLEEP_MV = 3300;     // below this: sleep to protect the battery
constexpr uint32_t BATTERY_WAKE_MV = 3500;      // after such a sleep, wake up on its own above this
constexpr uint8_t MPU_WAKE_THRESHOLD = 20;      // wake-up sensitivity, lower is more sensitive
