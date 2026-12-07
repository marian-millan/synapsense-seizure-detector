#include "signal_processing.h"
#include <math.h>

static constexpr uint32_t N = FEATURE_WINDOW_LEN;

// Calculate rhythmicity using normalized autocorrelation
static void extractRhythmicity(
    const float* signal,
    float mean,
    float& rhythmicity,
    float& dominantFrequency
) {
    // Search for frequencies between approximately 2 and 8 Hz
    static constexpr int MIN_LAG = (SAMPLE_RATE_HZ + 7) / 8;
    static constexpr int MAX_LAG = SAMPLE_RATE_HZ / 2;

    float correlations[MAX_LAG + 1] = {};
    float bestCorrelation = 0.0f;
    int bestLag = 0;

    for (int lag = MIN_LAG; lag <= MAX_LAG; lag++) {
        float numerator = 0.0f;
        float energy1 = 0.0f;
        float energy2 = 0.0f;

        for (uint32_t i = 0; i < N - lag; i++) {
            float x = signal[i] - mean;
            float y = signal[i + lag] - mean;

            numerator += x * y;
            energy1 += x * x;
            energy2 += y * y;
        }

        float denominator = sqrtf(energy1 * energy2);

        if (denominator > 1e-8f) {
            correlations[lag] = numerator / denominator;
        }

        if (correlations[lag] > bestCorrelation) {
            bestCorrelation = correlations[lag];
            bestLag = lag;
        }
    }

    if (bestLag == 0) {
        rhythmicity = 0.0f;
        dominantFrequency = 0.0f;
        return;
    }

    // Prefer the first strong correlation peak to avoid
    // selecting multiples of the fundamental period
    for (int lag = MIN_LAG; lag <= MAX_LAG; lag++) {
        bool leftPeak = lag == MIN_LAG ||
                        correlations[lag] >= correlations[lag - 1];

        bool rightPeak = lag == MAX_LAG ||
                         correlations[lag] >= correlations[lag + 1];

        if (leftPeak && rightPeak &&
            correlations[lag] >= 0.95f * bestCorrelation) {
            bestLag = lag;
            break;
        }
    }

    rhythmicity = correlations[bestLag];
    dominantFrequency = (float)SAMPLE_RATE_HZ / bestLag;
}

MotionFeatures extractFeatures(const ImuSample* samples) {
    MotionFeatures features = {};

    float accelMagnitude[N];
    float axisMean[3] = {};
    float axisVariance[3] = {};

    float accelSum = 0.0f;
    float gyroSum = 0.0f;

    float accelMin = INFINITY;
    float accelMax = -INFINITY;

    // Calculate magnitudes and sums
    for (uint32_t i = 0; i < N; i++) {
        const ImuSample& s = samples[i];

        float a = sqrtf(
            s.ax * s.ax +
            s.ay * s.ay +
            s.az * s.az
        );

        float g = sqrtf(
            s.gx * s.gx +
            s.gy * s.gy +
            s.gz * s.gz
        );

        accelMagnitude[i] = a;

        accelSum += a;
        gyroSum += g;

        if (a < accelMin) accelMin = a;
        if (a > accelMax) accelMax = a;

        axisMean[0] += s.ax;
        axisMean[1] += s.ay;
        axisMean[2] += s.az;
    }

    features.accelMean = accelSum / N;
    features.gyroMean = gyroSum / N;
    features.accelPeakToPeak = accelMax - accelMin;

    for (int axis = 0; axis < 3; axis++) {
        axisMean[axis] /= N;
    }

    // Calculate acceleration magnitude and axis variances
    for (uint32_t i = 0; i < N; i++) {
        float diff = accelMagnitude[i] - features.accelMean;
        features.accelVariance += diff * diff;

        float dx = samples[i].ax - axisMean[0];
        float dy = samples[i].ay - axisMean[1];
        float dz = samples[i].az - axisMean[2];

        axisVariance[0] += dx * dx;
        axisVariance[1] += dy * dy;
        axisVariance[2] += dz * dz;
    }

    features.accelVariance /= N;

    // Find the acceleration axis with the greatest variance
    int activeAxis = 0;

    for (int axis = 1; axis < 3; axis++) {
        if (axisVariance[axis] > axisVariance[activeAxis]) {
            activeAxis = axis;
        }
    }

    // Extract the most active axis for rhythmicity analysis
    float signal[N];

    for (uint32_t i = 0; i < N; i++) {
        if (activeAxis == 0) {
            signal[i] = samples[i].ax;
        } else if (activeAxis == 1) {
            signal[i] = samples[i].ay;
        } else {
            signal[i] = samples[i].az;
        }
    }

    extractRhythmicity(
        signal,
        axisMean[activeAxis],
        features.rhythmicity,
        features.dominantFrequency
    );

    return features;
}