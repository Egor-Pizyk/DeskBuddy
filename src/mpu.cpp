#include "mpu.h"

#include <Arduino.h>
#include <Wire.h>

#include "config.h"

// Адреса и биты: документ RM-MPU-6000A, карта регистров MPU-6050.
constexpr uint8_t REG_SMPLRT_DIV = 0x19;
constexpr uint8_t REG_CONFIG = 0x1A;
constexpr uint8_t REG_ACCEL_CONFIG = 0x1C;
constexpr uint8_t REG_MOT_THR = 0x1F;
constexpr uint8_t REG_MOT_DUR = 0x20;
constexpr uint8_t REG_INT_PIN_CFG = 0x37;
constexpr uint8_t REG_INT_ENABLE = 0x38;
constexpr uint8_t REG_INT_STATUS = 0x3A;
constexpr uint8_t REG_ACCEL_XOUT_H = 0x3B;
constexpr uint8_t REG_PWR_MGMT_1 = 0x6B;
constexpr uint8_t REG_PWR_MGMT_2 = 0x6C;
constexpr uint8_t REG_WHO_AM_I = 0x75;

constexpr float LSB_PER_G = 8192.0f;  // для диапазона ±4 g

static bool writeReg(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDRESS);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

static bool readRegs(uint8_t reg, uint8_t *buf, uint8_t len) {
  Wire.beginTransmission(MPU_ADDRESS);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU_ADDRESS, len) != len) return false;
  for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

// Если плату перезагрузили посреди чтения, датчик ждёт тактов и держит SDA.
// Девять тактов дают ему закончить байт, затем STOP освобождает шину.
static void releaseBus() {
  pinMode(PIN_I2C_SDA, INPUT_PULLUP);
  pinMode(PIN_I2C_SCL, OUTPUT_OPEN_DRAIN);
  bool stuck = digitalRead(PIN_I2C_SDA) == LOW;
  for (int i = 0; i < 9; i++) {
    digitalWrite(PIN_I2C_SCL, LOW);
    delayMicroseconds(5);
    digitalWrite(PIN_I2C_SCL, HIGH);
    delayMicroseconds(5);
  }
  digitalWrite(PIN_I2C_SCL, LOW);
  pinMode(PIN_I2C_SDA, OUTPUT_OPEN_DRAIN);
  digitalWrite(PIN_I2C_SDA, LOW);
  delayMicroseconds(5);
  digitalWrite(PIN_I2C_SCL, HIGH);
  delayMicroseconds(5);
  digitalWrite(PIN_I2C_SDA, HIGH);
  delayMicroseconds(5);
  if (stuck) {
    Serial.printf("I2C: SDA была зажата, сейчас %s\n",
                  digitalRead(PIN_I2C_SDA) ? "свободна" : "всё ещё зажата");
  }
}

void mpuBeginBus() {
  Wire.end();
  releaseBus();
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, I2C_HZ);
}

int mpuWhoAmI() {
  uint8_t id;
  return readRegs(REG_WHO_AM_I, &id, 1) ? id : -1;
}

bool mpuSetup() {
  if (!writeReg(REG_PWR_MGMT_1, 0x80)) return false;  // сброс
  delay(100);
  return writeReg(REG_PWR_MGMT_1, 0x01)      // проснуться, такт от гироскопа
         && writeReg(REG_CONFIG, 0x02)       // фильтр 94 Гц, база 1 кГц
         && writeReg(REG_SMPLRT_DIV, 4)      // 1000 / (1 + 4) = 200 Гц
         && writeReg(REG_ACCEL_CONFIG, 0x08) // ±4 g
         && writeReg(REG_INT_PIN_CFG, 0x00)  // INT: активный высокий, push-pull, импульс
         && writeReg(REG_INT_ENABLE, 0x01);  // INT по готовности данных
}

bool mpuConfigured() {
  uint8_t power, range;
  return readRegs(REG_PWR_MGMT_1, &power, 1) && readRegs(REG_ACCEL_CONFIG, &range, 1) &&
         power == 0x01 && range == 0x08;
}

// Фильтр верхних частот (младшие биты ACCEL_CONFIG) в этой версии документа не описан,
// значения известны из старых версий: 1 включает фильтр, 7 запоминает текущее положение.
void mpuWatchForMotion() {
  uint8_t status;
  mpuBeginBus();
  writeReg(REG_PWR_MGMT_1, 0x80);  // сброс
  delay(100);
  writeReg(REG_PWR_MGMT_1, 0x00);
  writeReg(REG_ACCEL_CONFIG, 0x01);
  writeReg(REG_MOT_THR, MPU_WAKE_THRESHOLD);
  writeReg(REG_MOT_DUR, 1);
  writeReg(REG_INT_PIN_CFG, 0x20);  // активный высокий, держать до чтения статуса
  delay(50);
  writeReg(REG_ACCEL_CONFIG, 0x07);
  writeReg(REG_PWR_MGMT_2, 0x47);   // измерение 5 раз в секунду, гироскоп выключен
  writeReg(REG_INT_ENABLE, 0x40);   // INT только по движению
  writeReg(REG_PWR_MGMT_1, 0x28);   // экономный режим CYCLE, термометр выключен
  readRegs(REG_INT_STATUS, &status, 1);
}

bool mpuRead(Vec3 &out) {
  uint8_t b[6];
  if (!readRegs(REG_ACCEL_XOUT_H, b, sizeof(b))) return false;
  out.x = (int16_t)(b[0] << 8 | b[1]) / LSB_PER_G;
  out.y = (int16_t)(b[2] << 8 | b[3]) / LSB_PER_G;
  out.z = (int16_t)(b[4] << 8 | b[5]) / LSB_PER_G;
  return true;
}
