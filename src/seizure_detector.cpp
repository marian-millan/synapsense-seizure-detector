#include "seizure_detector.h"

// Provisional thresholds, to be tuned using recorded IMU data
static constexpr float MIN_ACCEL_VARIANCE = 0.05f;
static constexpr float MIN_GYRO_MEAN = 15.0f;
static constexpr float MIN_RHYTHMICITY = 0.75f;
static constexpr float MIN_FREQUENCY = 2.0f;
static constexpr float MAX_FREQUENCY = 8.0f;

static constexpr uint32_t REQUIRED_WINDOWS = 4;

DetectionResult SeizureDetector::update(
    const MotionFeatures& features
) {
    DetectionResult result = {};

    // Check whether the current window contains seizure-like motion
    result.candidate =
        features.accelVariance >= MIN_ACCEL_VARIANCE &&
        features.gyroMean >= MIN_GYRO_MEAN &&
        features.rhythmicity >= MIN_RHYTHMICITY &&
        features.dominantFrequency >= MIN_FREQUENCY &&
        features.dominantFrequency <= MAX_FREQUENCY;

    // Require consecutive positive windows
    if (result.candidate) {
        if (consecutiveWindows < REQUIRED_WINDOWS) {
            consecutiveWindows++;
        }
    } else {
        consecutiveWindows = 0;
    }

    result.confirmed = consecutiveWindows >= REQUIRED_WINDOWS;

    // Trigger only when transitioning to confirmed detection
    result.newDetection = result.confirmed && !previouslyDetected;

    previouslyDetected = result.confirmed;

    // Heuristic score based on rhythmicity
    if (result.confirmed) {
        float rhythm = features.rhythmicity;

        if (rhythm > 1.0f) {
            rhythm = 1.0f;
        }

        result.confidence = (uint8_t)(rhythm * 100.0f);
    }

    return result;
}

void SeizureDetector::reset() {
    consecutiveWindows = 0;
    previouslyDetected = false;
}
