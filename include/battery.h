#pragma once
#include <stdint.h>

// Battery level, read with the nRF52840's SAADC (its ADC) through registers,
// like the ADMUX / ADCSRA lab but on Nordic hardware.
//
// On the XIAO the battery goes through a 1M / 510k voltage divider to P0.31
// (analog input AIN7). P0.14 has to be LOW for the divider to work.
// Never drive P0.14 HIGH: P0.31 would then see the full battery voltage.

static const uint32_t BATTERY_PERIOD_MS = 60000;  // battery changes slowly
static const uint8_t  BATTERY_LOW_PCT   = 15;     // warn below this

void    batteryInit();
void    batteryUpdate();        // call every loop(), reads once a minute
void    batteryReadNow();       // force a reading right away
float   batteryVoltage();       // volts, from the last reading
uint8_t batteryPercent();       // 0-100, from the last reading
bool    batteryOnUsb();         // USB cable plugged in
