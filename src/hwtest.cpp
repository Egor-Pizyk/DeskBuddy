// Тест железа, отдельная сборка: pio run -e hwtest -t upload
// B: следующий экран, A: следующий шаг внутри экрана.
// Пока ни одна кнопка не нажата, экраны листаются сами.
#include <Arduino.h>

#include "battery_adc.h"
#include "button.h"
#include "config.h"
#include "display.h"
#include "mpu.h"

enum Screen { COLORS, ROTATION, BACKLIGHT, SENSORS, SCREEN_COUNT };
constexpr int STEPS[SCREEN_COUNT] = {6, 4, 4, 4};
constexpr uint32_t AUTO_STEP_MS = 2500;

Display lcd;
Button buttonA(PIN_BUTTON_A);
Button buttonB(PIN_BUTTON_B);

int screen = COLORS;
int step = 0;
bool autoMode = true;
uint32_t lastAutoStep = 0;
int pressesA = 0;
int pressesB = 0;

int whoAmI = -1;
bool accelOk = false;
Vec3 accel = {0, 0, 0};
uint32_t batteryMv = 0;
uint32_t intPerSecond = 0;
volatile uint32_t intCount = 0;

void IRAM_ATTR onMpuInt() { intCount = intCount + 1; }

// --- Экраны ---

void drawColors() {
  struct { uint16_t color, text; const char *name; } const list[] = {
      {TFT_RED, TFT_WHITE, "RED"},     {TFT_GREEN, TFT_BLACK, "GREEN"},
      {TFT_BLUE, TFT_WHITE, "BLUE"},   {TFT_WHITE, TFT_BLACK, "WHITE"},
      {TFT_BLACK, TFT_WHITE, "BLACK"}, {lcd.color565(0x8F, 0xE3, 0xFF), TFT_BLACK, "8FE3FF"},
  };
  lcd.setTextDatum(textdatum_t::middle_center);
  if (step == 0) {  // все цвета полосами
    for (int i = 0; i < 6; i++) {
      lcd.fillRect(0, i * 40, LCD_SIZE, 40, list[i].color);
      lcd.setTextColor(list[i].text);
      lcd.drawString(list[i].name, LCD_SIZE / 2, i * 40 + 20);
    }
  } else {  // один цвет на весь экран
    lcd.fillScreen(list[step - 1].color);
    lcd.setTextColor(list[step - 1].text);
    lcd.drawString(list[step - 1].name, LCD_SIZE / 2, LCD_SIZE / 2);
  }
}

void drawRotation() {
  const int last = LCD_SIZE - 1;
  lcd.setRotation(step);
  lcd.fillScreen(TFT_NAVY);
  lcd.drawRect(0, 0, LCD_SIZE, LCD_SIZE, TFT_WHITE);  // рамка в 1 пиксель по самому краю
  lcd.fillRect(0, 0, 12, 12, TFT_RED);                // левый верхний
  lcd.fillRect(last - 11, 0, 12, 12, TFT_GREEN);      // правый верхний
  lcd.fillRect(0, last - 11, 12, 12, TFT_YELLOW);     // левый нижний
  lcd.fillRect(last - 11, last - 11, 12, 12, TFT_WHITE);
  lcd.fillTriangle(120, 30, 95, 75, 145, 75, TFT_WHITE);  // стрелка вверх
  lcd.setTextColor(TFT_WHITE);
  lcd.setTextDatum(textdatum_t::middle_center);
  lcd.drawString("ROTATION " + String(step), 120, 130);
}

// Шаги: плавно, 100 %, 10 %, 0 %.
int backlightPercent() {
  if (step == 1) return 100;
  if (step == 2) return 10;
  if (step == 3) return 0;
  int phase = millis() / 10 % 200;  // 2 секунды в одну сторону
  return phase < 100 ? 100 - phase : phase - 100;
}

void drawBacklight() {
  const char *names[] = {"FADE", "100 %", "10 %", "0 %"};
  lcd.fillScreen(TFT_WHITE);
  lcd.setTextColor(TFT_BLACK);
  lcd.setTextDatum(textdatum_t::middle_center);
  lcd.drawString("BACKLIGHT", 120, 95);
  lcd.drawString(names[step], 120, 135);
}

void drawSensorRow(int row, const String &text, uint16_t color = TFT_WHITE) {
  lcd.setTextDatum(textdatum_t::top_left);
  lcd.setTextColor(color, TFT_BLACK);
  lcd.setTextPadding(LCD_SIZE - 10);  // затирает старый текст без мигания
  lcd.drawString(text, 10, 6 + row * 29);
  lcd.setTextPadding(0);
}

void drawSensors() {
  if (whoAmI < 0) {
    drawSensorRow(0, "MPU: no reply", TFT_RED);
  } else {
    bool expected = whoAmI == 0x68;
    drawSensorRow(0, "WHO_AM_I 0x" + String(whoAmI, HEX), expected ? TFT_GREEN : TFT_YELLOW);
  }
  drawSensorRow(1, accelOk ? "X " + String(accel.x, 2) : String("X --"));
  drawSensorRow(2, accelOk ? "Y " + String(accel.y, 2) : String("Y --"));
  drawSensorRow(3, accelOk ? "Z " + String(accel.z, 2) : String("Z --"));
  drawSensorRow(4, "INT " + String(intPerSecond) + " /s", intPerSecond ? TFT_GREEN : TFT_RED);
  String volts = String(batteryMv / 1000.0f, 2) + " V";
  drawSensorRow(5, "BAT " + volts + (batteryMv < BATTERY_ABSENT_MV ? " none" : ""));
  drawSensorRow(6, "A " + String(pressesA) + (buttonA.down ? "*" : ""));
  drawSensorRow(7, "B " + String(pressesB) + (buttonB.down ? "*" : ""));
}

void showScreen() {
  lcd.setRotation(0);
  lcd.setBrightness(255);
  if (screen == COLORS) drawColors();
  if (screen == ROTATION) drawRotation();
  if (screen == BACKLIGHT) drawBacklight();
  if (screen == SENSORS) {
    lcd.fillScreen(TFT_BLACK);
    drawSensors();
  }
}

void nextScreen() {
  screen = (screen + 1) % SCREEN_COUNT;
  step = 0;
  showScreen();
}

void nextStep() {
  step = (step + 1) % STEPS[screen];
  if (screen != SENSORS) showScreen();
}

// --- Опрос и вывод ---

void updateSensors() {
  accelOk = mpuRead(accel);
  batteryMv = readBatteryMv();
  if (screen == SENSORS) drawSensors();
}

void printStatus() {
  if (whoAmI < 0) {
    Serial.print("MPU не отвечает");
  } else {
    Serial.printf("WHO_AM_I 0x%02X", whoAmI);
  }
  if (accelOk) {
    Serial.printf(" | X %+.2f Y %+.2f Z %+.2f g", accel.x, accel.y, accel.z);
  } else {
    Serial.print(" | оси не читаются");
  }
  Serial.printf(" | INT %u/с | АКБ %u мВ%s | A:%d B:%d\n", (unsigned)intPerSecond,
                (unsigned)batteryMv, batteryMv < BATTERY_ABSENT_MV ? " (нет)" : "",
                buttonA.down, buttonB.down);
}

void setup() {
  Serial.begin(115200);
  // Не ставить 0: в ядре 2.0.17 счётчик попыток уходит ниже нуля, и вывод зависает,
  // если USB подключён, а порт никто не читает.
  Serial.setTxTimeoutMs(1);
  delay(1000);               // USB CDC нужно время, чтобы подключиться
  Serial.println("\nDeskBuddy, этап 1: тест железа");

  buttonA.begin();
  buttonB.begin();

  bool lcdOk = lcd.init();
  Serial.printf("Экран: init %s (ответить он не может, MISO нет)\n", lcdOk ? "ok" : "ошибка");
  lcd.setFont(&fonts::Font4);
  showScreen();

  // Подтяжка вниз: если провод INT не подключён, счётчик останется нулём.
  pinMode(PIN_MPU_INT, INPUT_PULLDOWN);
  attachInterrupt(digitalPinToInterrupt(PIN_MPU_INT), onMpuInt, RISING);
  mpuBeginBus();
  whoAmI = mpuWhoAmI();
  Serial.printf("Настройка MPU: %s\n", mpuSetup() ? "ok" : "ошибка");
}

void loop() {
  static uint32_t lastSensors = 0;
  static uint32_t lastStatus = 0;
  uint32_t now = millis();

  if (buttonA.pressed()) {
    autoMode = false;
    pressesA++;
    Serial.println("Нажата A");
    nextStep();
  }
  if (buttonB.pressed()) {
    autoMode = false;
    pressesB++;
    Serial.println("Нажата B");
    nextScreen();
  }

  if (autoMode && now - lastAutoStep >= AUTO_STEP_MS) {
    lastAutoStep = now;
    if (step + 1 < STEPS[screen]) nextStep();
    else nextScreen();
  }

  if (screen == BACKLIGHT) lcd.setBrightness(backlightPercent() * 255 / 100);

  if (now - lastSensors >= 200) {
    lastSensors = now;
    updateSensors();
  }
  if (now - lastStatus >= 1000) {
    lastStatus = now;
    noInterrupts();
    intPerSecond = intCount;
    intCount = 0;
    interrupts();
    printStatus();
  }
}
