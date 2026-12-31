// Все пины и пороги проекта. В других файлах чисел железа быть не должно.
#pragma once
#include <stdint.h>

// --- Экран ST7789 240x240, SPI без CS и MISO ---
// SCK и SDA припаяны наоборот относительно исходной схемы, проверено по ответу экрана.
constexpr int PIN_LCD_SCK = 6;
constexpr int PIN_LCD_MOSI = 5;
constexpr int PIN_LCD_RST = 7;
constexpr int PIN_LCD_DC = 9;  // влияет на загрузку: при старте не притягивать к земле
constexpr int PIN_LCD_BLK = 10;

constexpr bool LCD_HAS_BLK = true;  // false, если BLK не подключён
constexpr uint32_t LCD_BLK_PWM_HZ = 5000;
constexpr uint32_t LCD_SPI_HZ = 40000000;  // при помехах на экране снизить до 20000000
constexpr int LCD_SIZE = 240;
constexpr int LCD_MEMORY_HEIGHT = 320;  // память контроллера больше экрана
constexpr int LCD_OFFSET_X = 0;
constexpr int LCD_OFFSET_Y = 0;
constexpr bool LCD_INVERT = true;      // если цвета как на негативе, поменять
constexpr bool LCD_RGB_ORDER = true;   // если красный и синий перепутаны, поменять

// --- MPU-6050, I2C ---
constexpr int PIN_I2C_SDA = 20;
constexpr int PIN_I2C_SCL = 21;
constexpr int PIN_MPU_INT = 0;
constexpr uint8_t MPU_ADDRESS = 0x68;
constexpr uint32_t I2C_HZ = 400000;
constexpr int MPU_MAX_ERRORS = 5;              // столько ошибок подряд, и датчик перезапускаем
constexpr uint32_t MPU_RETRY_MS = 1000;        // пауза между перезапусками
constexpr uint32_t MPU_CHECK_MS = 2000;        // проверка, что датчик не сбросил настройки
constexpr uint32_t MPU_WARNING_MS = 3000;      // молчит дольше: предупреждение на экране

// --- Кнопки, замыкают на GND ---
constexpr int PIN_BUTTON_A = 4;
constexpr int PIN_BUTTON_B = 3;
constexpr uint32_t DEBOUNCE_MS = 25;
constexpr uint32_t BOTH_WAIT_MS = 120;   // столько ждём вторую кнопку
constexpr uint32_t BOTH_SHORT_MS = 800;  // дольше: это уже не короткое нажатие
constexpr uint32_t BOTH_LONG_MS = 3000;  // удержание обеих запускает калибровку

// --- Аккумулятор через делитель 100к/100к ---
constexpr int PIN_BATTERY = 1;
constexpr int BATTERY_DIVIDER = 2;
constexpr int BATTERY_SAMPLES = 32;
constexpr uint32_t BATTERY_ABSENT_MV = 2500;  // ниже этого считаем, что аккумулятора нет
constexpr float BATTERY_CORRECTION = 1.0f;     // показание мультиметра / показание робота
constexpr uint32_t BATTERY_PERIOD_MS = 1000;
constexpr float BATTERY_SMOOTHING = 0.1f;      // сглаживание, около 10 секунд
constexpr int BATTERY_LOW_PERCENT = 10;        // просим зарядить
constexpr int BATTERY_LOW_EXIT = 14;           // перестаём просить выше этого
constexpr int BATTERY_FULL_EXIT = 95;          // перестаём показывать «полный» ниже этого
constexpr uint32_t BATTERY_SHOW_MS = 4000;     // показ заряда по двум кнопкам
constexpr uint32_t BATTERY_JOY_MS = 60000;     // радуется, когда зарядился

// Примерная кривая Li-Po. Процент по напряжению всегда приблизительный.
struct BatteryPoint {
  uint16_t mv;
  uint8_t percent;
};
constexpr BatteryPoint BATTERY_CURVE[] = {{3300, 0},  {3610, 5},  {3690, 10}, {3730, 20}, {3770, 30}, {3800, 40},
                                          {3840, 50}, {3870, 60}, {3950, 70}, {4020, 80}, {4110, 95}, {4150, 100}};
constexpr int BATTERY_CURVE_SIZE = sizeof(BATTERY_CURVE) / sizeof(BATTERY_CURVE[0]);

// --- Ориентация ---
constexpr float POSE_AXIS_G = 0.8f;       // ось смотрит вверх, если на ней не меньше этого (наклон до 37°)
constexpr float POSE_GRAVITY_MIN = 0.8f;  // вне этих границ куб двигают, положение не определяем
constexpr float POSE_GRAVITY_MAX = 1.2f;
constexpr uint32_t POSE_HOLD_MS = 400;    // столько положение должно быть стабильным

// --- Калибровка ---
constexpr uint32_t CALIB_SETTLE_MS = 700;   // пауза после нажатия, чтобы куб успокоился
constexpr uint32_t CALIB_SAMPLE_MS = 1000;
constexpr uint32_t CALIB_TIMEOUT_MS = 60000;  // без нажатий отменяется, старая калибровка остаётся
constexpr uint32_t CALIB_MESSAGE_MS = 1500;
constexpr float CALIB_MAX_RANGE_G = 0.08f;  // больше: куб двигали, замер повторяем
constexpr float CALIB_MAX_DOT = 0.35f;      // насколько два замера могут быть не под прямым углом

// --- Жесты. Ускорения в g, без учёта силы тяжести ---
constexpr float GRAVITY_TAU_MS = 300;    // сглаживание для оценки силы тяжести
constexpr float ACTIVITY_TAU_MS = 60;    // как быстро затухает оценка движения
constexpr float MOVE_G = 0.06f;          // больше: куб двигается
constexpr uint32_t MOVE_END_MS = 100;    // столько тишины заканчивает движение
constexpr uint32_t REST_MS = 300;        // столько тишины считаем покоем
constexpr float KNOCK_G = 0.25f;         // короткий толчок из покоя не слабее этого
constexpr uint32_t LIFT_MS = 400;        // движение из покоя дольше этого: подняли
constexpr float SHAKE_G = 0.8f;          // размах при тряске
constexpr int SHAKE_SWINGS = 5;          // столько взмахов в разные стороны подряд
constexpr uint32_t SHAKE_SWING_MIN_MS = 40;   // чаще: это дребезг от стука
constexpr uint32_t SHAKE_SWING_MAX_MS = 400;  // реже: это не тряска
constexpr uint32_t SHAKE_PAUSE_MS = 1500;     // пауза до следующей тряски

// --- Лицо ---
constexpr uint32_t FRAME_MS = 33;  // около 30 кадров в секунду
constexpr uint32_t HAPPY_MS = 2000;
constexpr uint32_t SURPRISED_MS = 1200;
constexpr uint32_t SCARED_MS = 1500;
constexpr uint32_t DIZZY_MS = 3000;
constexpr uint32_t BLINK_MS = 180;
constexpr uint32_t BLINK_PAUSE_MIN_MS = 2000;
constexpr uint32_t BLINK_PAUSE_MAX_MS = 6000;
constexpr uint32_t GAZE_PAUSE_MIN_MS = 900;
constexpr uint32_t GAZE_PAUSE_MAX_MS = 3500;

// --- Таймер фокуса ---
constexpr uint32_t FOCUS_MS = 25UL * 60 * 1000;
constexpr uint32_t FOCUS_ALERT_MS = 30000;  // столько экран мигает после окончания
constexpr uint32_t FOCUS_BLINK_MS = 500;
constexpr uint32_t FOCUS_TEST_MS = 10000;   // клавиша f в Serial оставляет столько времени

// --- Сеть ---
constexpr char HOSTNAME[] = "deskbuddy";  // адрес deskbuddy.local
constexpr int WIFI_TX_POWER_QUARTER_DBM = 34;  // 34 / 4 = 8,5 дБм
constexpr uint32_t WIFI_RETRY_MS = 30000;
constexpr char TIME_ZONE[] = "EET-2EEST,M3.5.0/3,M10.5.0/4";  // Europe/Kyiv
constexpr char NTP_SERVER_1[] = "pool.ntp.org";
constexpr char NTP_SERVER_2[] = "time.google.com";
constexpr uint32_t HTTP_TIMEOUT_MS = 8000;

// --- Погода Open-Meteo ---
constexpr float WEATHER_LATITUDE = 50.45f;
constexpr float WEATHER_LONGITUDE = 30.52f;
constexpr uint32_t WEATHER_PERIOD_MS = 15UL * 60 * 1000;
constexpr uint32_t WEATHER_RETRY_MS = 60UL * 1000;
constexpr uint32_t WEATHER_STALE_MS = 2UL * 60 * 60 * 1000;  // старее не показываем

// --- Окно: восход и закат, пока их не прислала погода ---
constexpr int DEFAULT_SUNRISE_MIN = 7 * 60;
constexpr int DEFAULT_SUNSET_MIN = 19 * 60;

// --- Claude Code ---
constexpr int CLAUDE_MAX_SESSIONS = 8;
constexpr int CLAUDE_ID_LENGTH = 8;  // столько первых символов session_id различаем
// Сколько показывать состояние, если новых сообщений от сессии нет.
constexpr uint32_t CLAUDE_DONE_MS = 5UL * 60 * 1000;
constexpr uint32_t CLAUDE_ERROR_MS = 10UL * 60 * 1000;
constexpr uint32_t CLAUDE_WORKING_MS = 30UL * 60 * 1000;
constexpr uint32_t CLAUDE_WAITING_MS = 2UL * 60 * 60 * 1000;
constexpr uint32_t LAMP_RAINBOW_MS = 60000;  // полный круг цветов лампы

// --- Яркость и частота кадров ---
constexpr int BRIGHTNESS_ACTIVE = 170;       // из 255
constexpr int BRIGHTNESS_IDLE = 45;
constexpr uint32_t IDLE_AFTER_MS = 60000;    // столько без движения и кнопок до приглушения
constexpr uint32_t FRAME_IDLE_MS = 50;       // 20 кадров в секунду, когда никого нет
constexpr uint32_t FRAME_STATIC_MS = 200;    // часы, погода и таймер почти не меняются

// --- Сон ---
constexpr uint32_t SLEEP_FACE_DOWN_MS = 3000;
constexpr uint32_t SLEEP_MIN_AWAKE_MS = 15000;  // после включения не засыпать: окно для OTA
constexpr uint32_t SLEEP_CHECK_S = 60;          // самопроверка во сне
constexpr uint32_t BATTERY_SLEEP_MV = 3300;     // ниже: сон, чтобы не испортить аккумулятор
constexpr uint32_t BATTERY_WAKE_MV = 3500;      // после такого сна просыпаться сам выше этого
constexpr uint8_t MPU_WAKE_THRESHOLD = 20;      // чувствительность пробуждения, меньше: чутче
