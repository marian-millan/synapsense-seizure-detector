#include <Arduino.h>
#include <nrf.h>
#include "battery.h"
#include "ble_link.h"

#define VBAT_ENABLE_PIN  14              // P0.14, must stay LOW
static const float DIVIDER = 1510.0f / 510.0f;   // (1M + 510k) / 510k

static float    lastVolts   = 0;
static uint8_t  lastPercent = 0;
static uint32_t lastRead    = 0;
static bool     lowWarned   = false;

// ---------------------------------------------------------------------------
// SAADC, one channel, one sample at a time

static void saadcSetup() {
  // Channel 0 reads AIN7 (P0.31), single-ended
  NRF_SAADC->CH[0].PSELP = SAADC_CH_PSELP_PSELP_AnalogInput7;
  NRF_SAADC->CH[0].PSELN = SAADC_CH_PSELN_PSELN_NC;

  NRF_SAADC->CH[0].CONFIG =
      (SAADC_CH_CONFIG_GAIN_Gain1_6    << SAADC_CH_CONFIG_GAIN_Pos)    |  // 0.6 V ref / (1/6) = 3.6 V full scale
      (SAADC_CH_CONFIG_REFSEL_Internal << SAADC_CH_CONFIG_REFSEL_Pos)  |  // internal 0.6 V reference
      (SAADC_CH_CONFIG_TACQ_40us       << SAADC_CH_CONFIG_TACQ_Pos)    |  // long settle: divider is high-impedance
      (SAADC_CH_CONFIG_MODE_SE         << SAADC_CH_CONFIG_MODE_Pos)    |  // single-ended
      (SAADC_CH_CONFIG_RESP_Bypass     << SAADC_CH_CONFIG_RESP_Pos)    |
      (SAADC_CH_CONFIG_RESN_Bypass     << SAADC_CH_CONFIG_RESN_Pos)    |
      (SAADC_CH_CONFIG_BURST_Disabled  << SAADC_CH_CONFIG_BURST_Pos);

  NRF_SAADC->RESOLUTION = SAADC_RESOLUTION_VAL_12bit;  // 0-4095
  NRF_SAADC->OVERSAMPLE = SAADC_OVERSAMPLE_OVERSAMPLE_Over8x;  // hardware averages 8 samples
  NRF_SAADC->INTENCLR   = 0xFFFFFFFF;                          // we poll, no interrupts
}

static int16_t saadcSample() {
  volatile int16_t result = 0;

  NRF_SAADC->RESULT.PTR    = (uint32_t)&result;   // where the ADC writes (EasyDMA)
  NRF_SAADC->RESULT.MAXCNT = 1;
  NRF_SAADC->ENABLE = SAADC_ENABLE_ENABLE_Enabled;

  NRF_SAADC->EVENTS_STARTED = 0;
  NRF_SAADC->TASKS_START = 1;
  while (!NRF_SAADC->EVENTS_STARTED) {}

  // With oversampling, each SAMPLE task takes one of the 8 samples
  NRF_SAADC->EVENTS_END = 0;
  while (!NRF_SAADC->EVENTS_END) {
    NRF_SAADC->EVENTS_DONE = 0;
    NRF_SAADC->TASKS_SAMPLE = 1;                  // like ADCSRA |= (1 << ADSC)
    while (!NRF_SAADC->EVENTS_DONE) {}
  }

  NRF_SAADC->EVENTS_STOPPED = 0;
  NRF_SAADC->TASKS_STOP = 1;
  while (!NRF_SAADC->EVENTS_STOPPED) {}

  NRF_SAADC->ENABLE = SAADC_ENABLE_ENABLE_Disabled;  // off between readings to save power
  return result < 0 ? 0 : result;
}

static void saadcCalibrate() {
  NRF_SAADC->ENABLE = SAADC_ENABLE_ENABLE_Enabled;
  NRF_SAADC->EVENTS_CALIBRATEDONE = 0;
  NRF_SAADC->TASKS_CALIBRATEOFFSET = 1;
  while (!NRF_SAADC->EVENTS_CALIBRATEDONE) {}
  NRF_SAADC->ENABLE = SAADC_ENABLE_ENABLE_Disabled;
}

// ---------------------------------------------------------------------------

// Rough LiPo discharge curve: voltage -> percent, straight lines in between
static uint8_t voltsToPercent(float v) {
  static const float table[][2] = {
    {4.20f, 100}, {4.10f, 90}, {4.00f, 78}, {3.90f, 63}, {3.80f, 45},
    {3.70f, 25},  {3.60f, 10}, {3.50f, 3},  {3.30f, 0},
  };
  const int n = sizeof(table) / sizeof(table[0]);
  if (v >= table[0][0]) return 100;
  if (v <= table[n - 1][0]) return 0;
  for (int i = 1; i < n; i++) {
    if (v >= table[i][0]) {
      float t = (v - table[i][0]) / (table[i - 1][0] - table[i][0]);
      return (uint8_t)(table[i][1] + t * (table[i - 1][1] - table[i][1]) + 0.5f);
    }
  }
  return 0;
}

void batteryReadNow() {
  int16_t raw = saadcSample();
  float pinVolts = raw * 3.6f / 4096.0f;
  lastVolts   = pinVolts * DIVIDER;
  lastPercent = voltsToPercent(lastVolts);
  lastRead    = millis();

  bleSetBattery(lastPercent);

  Serial.print("BAT: "); Serial.print(lastVolts, 2); Serial.print(" V, ");
  Serial.print(lastPercent); Serial.print("%");
  Serial.println(batteryOnUsb() ? " (USB connected)" : "");

  // Low battery is a device fault, reported on Status, not as a seizure alert.
  // Hysteresis: warn once below 15%, warn again only after going above 20%.
  if (!batteryOnUsb() && lastPercent < BATTERY_LOW_PCT && !lowWarned) {
    char msg[40];
    snprintf(msg, sizeof(msg), "LOW BATTERY: %u%%", lastPercent);
    bleSendStatus(msg);
    lowWarned = true;
  } else if (lastPercent > BATTERY_LOW_PCT + 5) {
    lowWarned = false;
  }
}

void batteryInit() {
  NRF_P0->DIRSET = (1UL << VBAT_ENABLE_PIN);   // output...
  NRF_P0->OUTCLR = (1UL << VBAT_ENABLE_PIN);   // ...LOW, and it stays LOW

  saadcSetup();
  saadcCalibrate();
  batteryReadNow();
}

void batteryUpdate() {
  if (millis() - lastRead >= BATTERY_PERIOD_MS) batteryReadNow();
}

float   batteryVoltage() { return lastVolts; }
uint8_t batteryPercent() { return lastPercent; }

bool batteryOnUsb() {
  return NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk;
}
