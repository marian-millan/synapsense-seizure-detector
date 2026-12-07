#pragma once

#include "imu.h"
#include "sampler.h"

// Analyze the most recent 2 seconds of IMU data
static constexpr uint32_t FEATURE_WINDOW_LEN = SAMPLE_RATE_HZ * 2;

struct MotionFeatures {
    float accelMean;
    float accelVariance;
    float accelPeakToPeak;
    float gyroMean;
    float rhythmicity;
    float dominantFrequency;
};

MotionFeatures extractFeatures(const ImuSample* samples);
