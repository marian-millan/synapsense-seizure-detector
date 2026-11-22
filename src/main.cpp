// SynapSense - wrist-worn seizure detection prototype
// First bring-up test: LED + IMU streaming over serial + BLE advertising.
//
// LED meaning:
//   green blink : running
//   blue on     : phone connected over BLE
//   red on      : IMU or BLE failed to start

#include <Arduino.h>
#include "led.h"
#include "imu.h"
#include "ble_link.h"

// Stream IMU data over serial (Teleplot format)? Set in platformio.ini:
//   -D PRINT_IMU=1  -> print ax..gz at 50 Hz
//   -D PRINT_IMU=0  -> quiet, so BLE / debug lines are readable
#ifndef PRINT_IMU
#define PRINT_IMU 0
#endif

static const uint32_t SAMPLE_PERIOD_MS = 20;    // 50 Hz
static const uint32_t HEARTBEAT_MS     = 500;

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

  if (!imuOk || !bleOk) ledOn(LED_RED_BIT);
}

void loop() {
  static uint32_t lastSample = 0;
  static uint32_t lastBeat = 0;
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
  }

  if (now - lastBeat >= HEARTBEAT_MS) {
    lastBeat = now;
    ledToggle(LED_GREEN_BIT);
    if (bleConnected()) ledOn(LED_BLUE_BIT); else ledOff(LED_BLUE_BIT);
  }
}
