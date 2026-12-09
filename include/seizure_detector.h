#pragma once

#include "signal_processing.h"

// Analyze a new window every 0.5 seconds
static constexpr uint32_t DETECTION_INTERVAL = SAMPLE_RATE_HZ / 2;
// Seizure-like checks needed in a row (6 x 0.5 s = ~4.5 s of shaking)
static constexpr uint32_t REQUIRED_WINDOWS = 6;

struct DetectionResult {
    bool candidate;
    bool confirmed;
    bool newDetection;
    uint8_t confidence;
};

class SeizureDetector {
public:
    DetectionResult update(const MotionFeatures& features);
    void reset();

private:
    uint32_t consecutiveWindows = 0;
    bool previouslyDetected = false;
};
