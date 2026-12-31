#include "mpu.h"

#include <Arduino.h>
#include <Wire.h>

#include "config.h"

// Addresses and bits: document RM-MPU-6000A, MPU-6050 register map.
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

constexpr float LSB_PER_G = 8192.0f;  // for the ±4 g range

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

// If the board restarted in the middle of a read, the sensor waits for clocks and holds SDA.
// Nine clocks let it finish the byte, then STOP frees the bus.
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
    Serial.printf("I2C: SDA was held low, now %s\n",
                  digitalRead(PIN_I2C_SDA) ? "free" : "still held");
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
  if (!writeReg(REG_PWR_MGMT_1, 0x80)) return false;  // reset
  delay(100);
  return writeReg(REG_PWR_MGMT_1, 0x01)      // wake up, clock from the gyroscope
         && writeReg(REG_CONFIG, 0x02)       // 94 Hz filter, 1 kHz base rate
         && writeReg(REG_SMPLRT_DIV, 4)      // 1000 / (1 + 4) = 200 Hz
         && writeReg(REG_ACCEL_CONFIG, 0x08) // ±4 g
         && writeReg(REG_INT_PIN_CFG, 0x00)  // INT: active high, push-pull, pulse
         && writeReg(REG_INT_ENABLE, 0x01);  // INT on data ready
}

bool mpuConfigured() {
  uint8_t power, range;
  return readRegs(REG_PWR_MGMT_1, &power, 1) && readRegs(REG_ACCEL_CONFIG, &range, 1) &&
         power == 0x01 && range == 0x08;
}

// The high-pass filter (low bits of ACCEL_CONFIG) is not described in this document version,
// the values are known from older ones: 1 enables the filter, 7 holds the current position.
void mpuWatchForMotion() {
  uint8_t status;
  mpuBeginBus();
  writeReg(REG_PWR_MGMT_1, 0x80);  // reset
  delay(100);
  writeReg(REG_PWR_MGMT_1, 0x00);
  writeReg(REG_ACCEL_CONFIG, 0x01);
  writeReg(REG_MOT_THR, MPU_WAKE_THRESHOLD);
  writeReg(REG_MOT_DUR, 1);
  writeReg(REG_INT_PIN_CFG, 0x20);  // active high, hold until the status is read
  delay(50);
  writeReg(REG_ACCEL_CONFIG, 0x07);
  writeReg(REG_PWR_MGMT_2, 0x47);   // 5 samples per second, gyroscope off
  writeReg(REG_INT_ENABLE, 0x40);   // INT on motion only
  writeReg(REG_PWR_MGMT_1, 0x28);   // low-power CYCLE mode, thermometer off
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
