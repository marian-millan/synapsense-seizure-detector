// SynapSense IMU test sketch — streams accel + gyro as CSV over USB serial.
// Board: XIAO nRF52840 Sense.

#include <Arduino.h>
#include <Wire.h>
#include <LSM6DS3.h>

LSM6DS3 imu(I2C_MODE, 0x6A);   // on-board IMU (LSM6DS3TR-C)

const uint32_t SAMPLE_HZ = 100;                  // try 50 vs 100 later
const uint32_t PERIOD_US = 1000000UL / SAMPLE_HZ;
uint32_t nextSample = 0;

void setup() {
  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 5000) {}     // wait for USB, max 5 s

#ifdef PIN_LSM6DS3TR_C_POWER                     // non-mbed core: IMU needs power pin
  pinMode(PIN_LSM6DS3TR_C_POWER, OUTPUT);
  digitalWrite(PIN_LSM6DS3TR_C_POWER, HIGH);
  delay(10);
#endif

  // Wide ranges so hard shaking doesn't clip. Narrow later if signals are small.
  imu.settings.accelRange      = 16;     // ±16 g
  imu.settings.gyroRange       = 2000;   // ±2000 deg/s
  imu.settings.accelSampleRate = 104;    // Hz, sensor's internal rate
  imu.settings.gyroSampleRate  = 104;

  if (imu.begin() != 0) {
    Serial.println("# IMU init FAILED");
    pinMode(LED_RED, OUTPUT);
    while (1) { digitalWrite(LED_RED, !digitalRead(LED_RED)); delay(200); }
  }
  Serial.println("t_ms,ax,ay,az,gx,gy,gz");      // header (g, g, g, dps, dps, dps)
  nextSample = micros();
}

void loop() {
  if ((int32_t)(micros() - nextSample) < 0) return;   // not time yet
  nextSample += PERIOD_US;

  Serial.print(millis());                       Serial.print(',');
  Serial.print(imu.readFloatAccelX(), 4);       Serial.print(',');
  Serial.print(imu.readFloatAccelY(), 4);       Serial.print(',');
  Serial.print(imu.readFloatAccelZ(), 4);       Serial.print(',');
  Serial.print(imu.readFloatGyroX(), 2);        Serial.print(',');
  Serial.print(imu.readFloatGyroY(), 2);        Serial.print(',');
  Serial.println(imu.readFloatGyroZ(), 2);
}