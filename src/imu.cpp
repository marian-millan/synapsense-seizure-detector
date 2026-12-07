#include <Arduino.h>
#include <math.h>
#include <Wire.h>
#include <LSM6DS3.h>
#include "imu.h"

static LSM6DS3 imu(I2C_MODE, 0x6A);

// Calibration from imu-test/ (Marian's six-position test). These belong to
// the board that was measured: every chip is slightly different, so redo the
// test and update them if the final watch uses another board.
static const ImuSample MEASURED_OFFSET = {
  0.003f, -0.014f, 0.022f,   // accel, g
  1.3f,   -3.5f,   -0.9f,    // gyro, deg/s (used if startup calibration fails)
};

static ImuSample offset = MEASURED_OFFSET;   // subtracted from every reading

// Startup gyro calibration
static const int   CAL_SAMPLES     = 100;    // 100 x 10 ms = 1 s
static const float CAL_GYRO_SPREAD = 5.0f;   // deg/s, more than this = moving
static const float CAL_ACC_SPREAD  = 0.05f;  // g, more than this = moving
static const float CAL_GYRO_MAX    = 10.0f;  // deg/s, a bias bigger than this is suspicious

static void readRaw(float v[6]) {
  v[0] = imu.readFloatAccelX();
  v[1] = imu.readFloatAccelY();
  v[2] = imu.readFloatAccelZ();
  v[3] = imu.readFloatGyroX();
  v[4] = imu.readFloatGyroY();
  v[5] = imu.readFloatGyroZ();
}

// A still gyro should read 0, so whatever it averages while still is its bias.
// If the watch moves during that second, the average would be real motion, so
// throw it away and keep the measured values instead.
static bool calibrateGyro() {
  float lo[6], hi[6], sum[6] = {0};

  delay(100);   // let the sensor settle after power-up
  for (int n = 0; n < CAL_SAMPLES; n++) {
    float v[6];
    readRaw(v);
    for (int i = 0; i < 6; i++) {
      if (n == 0 || v[i] < lo[i]) lo[i] = v[i];
      if (n == 0 || v[i] > hi[i]) hi[i] = v[i];
      sum[i] += v[i];
    }
    delay(10);
  }

  for (int i = 0; i < 6; i++) {
    float limit = i < 3 ? CAL_ACC_SPREAD : CAL_GYRO_SPREAD;
    if (hi[i] - lo[i] > limit) return false;                              // moving
    if (i >= 3 && fabsf(sum[i] / CAL_SAMPLES) > CAL_GYRO_MAX) return false;  // steady turn
  }

  offset.gx = sum[3] / CAL_SAMPLES;
  offset.gy = sum[4] / CAL_SAMPLES;
  offset.gz = sum[5] / CAL_SAMPLES;
  return true;
}

bool imuInit() {
  if (imu.begin() != 0) return false;

  bool still = calibrateGyro();
  Serial.print("Gyro bias: ");
  Serial.print(offset.gx); Serial.print(", ");
  Serial.print(offset.gy); Serial.print(", ");
  Serial.print(offset.gz);
  Serial.println(still ? " deg/s (measured now)" : " deg/s (saved values, watch was moving)");
  return true;
}

void imuRead(ImuSample &s) {
  float v[6];
  readRaw(v);
  s.ax = v[0] - offset.ax;
  s.ay = v[1] - offset.ay;
  s.az = v[2] - offset.az;
  s.gx = v[3] - offset.gx;
  s.gy = v[4] - offset.gy;
  s.gz = v[5] - offset.gz;
}
