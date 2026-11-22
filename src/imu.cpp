#include "imu.h"
#include <Wire.h>
#include <LSM6DS3.h>

static LSM6DS3 imu(I2C_MODE, 0x6A);

bool imuInit() {
  return imu.begin() == 0;
}

void imuRead(ImuSample &s) {
  s.ax = imu.readFloatAccelX();
  s.ay = imu.readFloatAccelY();
  s.az = imu.readFloatAccelZ();
  s.gx = imu.readFloatGyroX();
  s.gy = imu.readFloatGyroY();
  s.gz = imu.readFloatGyroZ();
}
