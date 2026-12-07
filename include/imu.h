#pragma once

// IMU access (onboard LSM6DS3TR-C). Owner: data recording / algorithm.

struct ImuSample {
  float ax, ay, az;  // acceleration, g
  float gx, gy, gz;  // angular rate, deg/s
};

// Starts the IMU and measures the gyro bias for about a second (keep the watch
// still). Returns false if the IMU did not respond.
bool imuInit();
void imuRead(ImuSample &out);  // calibrated reading
