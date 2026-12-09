#include <cassert>
#include <cmath>
#include <iostream>

#include "signal_processing.h"
#include "seizure_detector.h"

static constexpr float PI = 3.14159265358979f;

static ImuSample samples[FEATURE_WINDOW_LEN];

// Generate stationary IMU data
void generateStationary() {
    for (uint32_t i = 0; i < FEATURE_WINDOW_LEN; i++) {
        samples[i] = {0, 0, 1, 0, 0, 0};
    }
}

// Generate periodic IMU motion
void generateRhythmic(
    float frequency,
    float accelAmplitude,
    float gyroAmplitude
) {
    for (uint32_t i = 0; i < FEATURE_WINDOW_LEN; i++) {
        float t = (float)i / SAMPLE_RATE_HZ;
        float wave = sinf(2.0f * PI * frequency * t);

        samples[i] = {
            0,
            0,
            1.0f + accelAmplitude * wave,
            0,
            gyroAmplitude * wave,
            0
        };
    }
}

// Generate reproducible irregular motion
void generateIrregular() {
    uint32_t state = 12345;

    for (uint32_t i = 0; i < FEATURE_WINDOW_LEN; i++) {
        state = state * 1664525u + 1013904223u;

        float noise =
            (float)(state >> 8) / 16777216.0f;

        noise = 2.0f * noise - 1.0f;

        samples[i] = {
            0,
            0,
            1.0f + 0.8f * noise,
            0,
            400.0f * noise,
            0
        };
    }
}

void printFeatures(const MotionFeatures& f) {
    std::cout
        << "  Accel mean: " << f.accelMean << "\n"
        << "  Accel variance: " << f.accelVariance << "\n"
        << "  Accel peak-to-peak: " << f.accelPeakToPeak << "\n"
        << "  Gyro mean: " << f.gyroMean << "\n"
        << "  Rhythmicity: " << f.rhythmicity << "\n"
        << "  Dominant frequency: " << f.dominantFrequency << "\n";
}

int main() {
    SeizureDetector detector;

    // Test 1: Stationary motion
    generateStationary();
    MotionFeatures stationary = extractFeatures(samples);

    printFeatures(stationary);

    assert(fabsf(stationary.accelMean - 1.0f) < 0.001f);
    assert(stationary.accelVariance < 0.001f);
    assert(stationary.gyroMean < 0.001f);
    assert(!detector.update(stationary).candidate);

    std::cout << "PASS: Stationary motion\n\n";

    // Test 2: Weak rhythmic motion
    generateRhythmic(4.0f, 0.02f, 2.0f);
    MotionFeatures weak = extractFeatures(samples);

    printFeatures(weak);
    assert(!detector.update(weak).candidate);

    std::cout << "PASS: Weak rhythmic motion\n\n";

    // Test 3: Strong irregular motion
    generateIrregular();
    MotionFeatures irregular = extractFeatures(samples);

    printFeatures(irregular);

    assert(irregular.accelVariance >= 0.10f);
    assert(irregular.gyroMean >= 150.0f);
    assert(!detector.update(irregular).candidate);

    std::cout << "PASS: Strong irregular motion\n\n";

    // Test 4: Strong rhythmic motion
    generateRhythmic(4.0f, 0.5f, 300.0f);
    MotionFeatures strong = extractFeatures(samples);

    printFeatures(strong);

    assert(strong.rhythmicity >= 0.75f);
    assert(fabsf(strong.dominantFrequency - 4.0f) < 0.5f);

    assert(detector.update(strong).candidate);

    std::cout << "PASS: Strong rhythmic motion\n\n";

    // Test 5: Insufficient consecutive positive windows
    detector.reset();

    for (uint32_t i = 0; i + 1 < REQUIRED_WINDOWS; i++) {
        DetectionResult result = detector.update(strong);

        assert(result.candidate);
        assert(!result.confirmed);
        assert(!result.newDetection);
    }

    assert(!detector.update(stationary).confirmed);

    std::cout << "PASS: Brief rhythmic motion\n";

    // Test 6: Sustained rhythmic motion
    detector.reset();

    for (uint32_t i = 0; i + 1 < REQUIRED_WINDOWS; i++) {
        assert(!detector.update(strong).confirmed);
    }

    DetectionResult result = detector.update(strong);

    assert(result.confirmed);
    assert(result.newDetection);
    assert(result.confidence >= 75);
    assert(result.confidence <= 100);

    std::cout << "PASS: Sustained rhythmic motion\n";

    // Test 7: Continuous motion does not repeat detection
    for (int i = 0; i < 10; i++) {
        result = detector.update(strong);

        assert(result.confirmed);
        assert(!result.newDetection);
    }

    std::cout << "PASS: No repeated detection\n";

    // Test 8: Motion stops and restarts
    result = detector.update(stationary);
    assert(!result.confirmed);

    for (uint32_t i = 0; i + 1 < REQUIRED_WINDOWS; i++) {
        assert(!detector.update(strong).confirmed);
    }

    result = detector.update(strong);

    assert(result.confirmed);
    assert(result.newDetection);

    std::cout << "PASS: Detection after motion restarts\n";

    std::cout << "\nALL TESTS PASSED\n";

    return 0;
}
