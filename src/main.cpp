// SynapSense - wrist-worn seizure detection prototype
//
// LED meaning:
//   green blink      : monitoring
//   red fast blink   : pre-alert (10 s to cancel)
//   red solid        : alert sent, or IMU/BLE failed to start
//   blue on          : phone connected over BLE

#include <Arduino.h>
#include "led.h"
#include "imu.h"
#include "ble_link.h"
#include "alert.h"
#include "battery.h"

// Stream IMU data over serial (Teleplot format)? Set in platformio.ini:
//   -D PRINT_IMU=1  -> print ax..gz at 50 Hz
//   -D PRINT_IMU=0  -> quiet, so BLE / debug lines are readable
#ifndef PRINT_IMU
#define PRINT_IMU 0
#endif

static const uint32_t SAMPLE_PERIOD_MS = 20;    // 50 Hz

static bool imuOk = false;

void setup() {
  ledInit();

  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 2000) {}   // don't block when on battery

  imuOk = imuInit();
  bool bleOk = bleInit();

  Serial.print("IMU: "); Serial.println(imuOk ? "OK" : "FAILED");
  Serial.print("BLE: "); Serial.println(bleOk ? "advertising as SynapSense" : "FAILED");

  batteryInit();          // after BLE: it updates the Battery Service
  alertInit();
  alertSetFault(!imuOk || !bleOk);
}

void loop() {
  static uint32_t lastSample = 0;
  uint32_t now = millis();

  blePoll();

  // TODO: replace millis() polling with a hardware timer (RTC) interrupt
  if (imuOk && now - lastSample >= SAMPLE_PERIOD_MS) {
    lastSample = now;
    ImuSample s;
    imuRead(s);
#if PRINT_IMU
    // Teleplot format, same as the class examples
    Serial.print(">ax:"); Serial.println(s.ax);
    Serial.print(">ay:"); Serial.println(s.ay);
    Serial.print(">az:"); Serial.println(s.az);
    Serial.print(">gx:"); Serial.println(s.gx);
    Serial.print(">gy:"); Serial.println(s.gy);
    Serial.print(">gz:"); Serial.println(s.gz);
#endif
    // TODO (detector): when a seizure-like pattern is found, call
    //   alertDetected(confidence);   // confidence 0-100
  }

  batteryUpdate();
  alertUpdate();
}
