#pragma once

// IMU access (onboard LSM6DS3TR-C). Owner: data recording / algorithm.

struct ImuSample {
  float ax, ay, az;  // acceleration, g
  float gx, gy, gz;  // angular rate, deg/s
};

bool imuInit();                // returns false if the IMU did not respond
void imuRead(ImuSample &out);
