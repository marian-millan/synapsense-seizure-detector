#pragma once
#include <stdint.h>
#include "imu.h"

// IMU sampling on a hardware timer, plus a window of recent samples.
//
// TIMER4 runs in compare-and-clear mode (like CTC mode on the AVR) and fires
// an interrupt every 20 ms. The interrupt only counts ticks; the main loop
// then reads the IMU and stores the sample in a ring buffer. (The IMU is on
// I2C, and mbed's I2C driver can't be used from inside an interrupt.)

static const uint32_t SAMPLE_RATE_HZ = 50;
static const uint32_t WINDOW_SECONDS = 5;
static const uint32_t WINDOW_LEN     = SAMPLE_RATE_HZ * WINDOW_SECONDS;  // 250

void samplerInit();          // start TIMER4
bool samplerUpdate();        // call every loop(); true when a new sample was stored

const ImuSample &samplerLatest();          // newest sample
uint32_t samplerCount();                   // samples in the window (fills up to WINDOW_LEN)
// Copy the newest n samples into out[], oldest first. Returns how many were copied.
uint32_t samplerWindow(ImuSample *out, uint32_t n);
uint32_t samplerMissed();                  // ticks the loop was too slow to handle
