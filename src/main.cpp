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
#include "sampler.h"
#include "seizure_detector.h"

// Stream IMU data over serial (Teleplot format)? Set in platformio.ini:
//   -D PRINT_IMU=1  -> print ax..gz at 50 Hz
//   -D PRINT_IMU=0  -> quiet, so BLE / debug lines are readable
#ifndef PRINT_IMU
#define PRINT_IMU 0
#endif

// Print every detector check, for tuning? -D PRINT_DET=1 in platformio.ini
#ifndef PRINT_DET
#define PRINT_DET 0
#endif

static bool imuOk = false;

static SeizureDetector detector;

// Runs after every new IMU sample. Twice a second, checks the last 2 seconds
// of movement and starts the alert flow if it looks like a seizure.
static void runDetector() {
  static ImuSample recent[FEATURE_WINDOW_LEN];   // static: keeps 2.4 KB off the stack
  static uint32_t newSamples = 0;

  if (++newSamples < DETECTION_INTERVAL) return;
  newSamples = 0;

  // Not enough data yet (first 2 seconds after power on)
  if (samplerWindow(recent, FEATURE_WINDOW_LEN) < FEATURE_WINDOW_LEN) return;

  MotionFeatures f = extractFeatures(recent);
  DetectionResult r = detector.update(f);

  if (PRINT_DET || r.candidate) {   // normally only print suspicious movement
    Serial.print("DET: var ");  Serial.print(f.accelVariance, 3);
    Serial.print(", gyro ");    Serial.print(f.gyroMean, 1);
    Serial.print(", rhythm ");  Serial.print(f.rhythmicity, 2);
    Serial.print(", freq ");    Serial.print(f.dominantFrequency, 1);
    Serial.println(r.newDetection ? " Hz -> DETECTED" : " Hz");
  }

  if (r.newDetection) alertDetected(r.confidence);
}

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
  if (imuOk) samplerInit();  // 50 Hz timer interrupt
  alertInit();
  alertSetFault(!imuOk || !bleOk);
}

void loop() {
  static uint32_t samplesThisPeriod = 0;
  static uint32_t lastReport = 0;

  blePoll();

  // The timer interrupt ticks every 20 ms; samplerUpdate() reads the IMU
  // and stores the sample in the 5-second window.
  if (imuOk && samplerUpdate()) {
    samplesThisPeriod++;
    const ImuSample &s = samplerLatest();
#if PRINT_IMU
    // Teleplot format, same as the class examples
    Serial.print(">ax:"); Serial.println(s.ax);
    Serial.print(">ay:"); Serial.println(s.ay);
    Serial.print(">az:"); Serial.println(s.az);
    Serial.print(">gx:"); Serial.println(s.gx);
    Serial.print(">gy:"); Serial.println(s.gy);
    Serial.print(">gz:"); Serial.println(s.gz);
#else
    (void)s;
#endif
    runDetector();
  }

  // Every 10 s, check the sampling really runs at 50 Hz (expect 500)
  if (millis() - lastReport >= 10000) {
    lastReport = millis();
    Serial.print("IMU: "); Serial.print(samplesThisPeriod);
    Serial.print(" samples in 10 s, window "); Serial.print(samplerCount());
    Serial.print("/"); Serial.print(WINDOW_LEN);
    Serial.print(", missed "); Serial.println(samplerMissed());
    samplesThisPeriod = 0;
  }

  batteryUpdate();
  alertUpdate();
}
