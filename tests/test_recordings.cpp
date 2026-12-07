#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "signal_processing.h"
#include "seizure_detector.h"

bool testRecording(const std::string& path, bool expectNone) {
    std::ifstream file(path);

    if (!file.is_open()) {
        std::cerr << "Cannot open: " << path << "\n";
        return false;
    }

    std::vector<ImuSample> rawSamples;
    std::vector<double> timestamps;

    std::string line;
    std::getline(file, line); // Skip CSV header

    // Read raw CSV data
    while (std::getline(file, line)) {
        if (line.empty()) continue;

        std::replace(line.begin(), line.end(), ',', ' ');

        std::istringstream row(line);

        ImuSample s;
        double timestamp;

        if (!(row >> timestamp
                  >> s.ax >> s.ay >> s.az
                  >> s.gx >> s.gy >> s.gz)) {
            std::cerr << "Invalid CSV row in " << path << "\n";
            return false;
        }

        // Apply calibration offsets from imu.cpp
        s.ax -= 0.003f;
        s.ay -= -0.014f;
        s.az -= 0.022f;

        s.gx -= 1.3f;
        s.gy -= -3.5f;
        s.gz -= -0.9f;

        rawSamples.push_back(s);
        timestamps.push_back(timestamp);
    }

    if (rawSamples.size() < 2) {
        std::cerr << "Insufficient data\n";
        return false;
    }

    // Determine original sampling frequency
    std::vector<double> intervals;

    for (size_t i = 1; i < timestamps.size(); i++) {
        double dt = timestamps[i] - timestamps[i - 1];

        if (dt <= 0) {
            std::cerr << "Invalid timestamps\n";
            return false;
        }

        intervals.push_back(dt);
    }

    std::sort(intervals.begin(), intervals.end());

    double medianInterval = intervals[intervals.size() / 2];
    double sourceRate = 1000.0 / medianInterval;

    // Support both 100 Hz and 50 Hz recordings
    uint32_t stride;

    if (sourceRate >= 90 && sourceRate <= 110) {
        stride = 2;
    } else if (sourceRate >= 45 && sourceRate <= 55) {
        stride = 1;
    } else {
        std::cerr << "Unsupported sample rate: "
                  << sourceRate << " Hz\n";
        return false;
    }

    // Downsample to 50 Hz
    std::vector<ImuSample> samples;

    for (size_t i = 0; i < rawSamples.size(); i += stride) {
        samples.push_back(rawSamples[i]);
    }

    if (samples.size() < FEATURE_WINDOW_LEN) {
        std::cerr << "Recording too short\n";
        return false;
    }

    SeizureDetector detector;

    uint32_t windows = 0;
    uint32_t candidates = 0;
    uint32_t confirmed = 0;
    uint32_t detections = 0;

    float maxVariance = 0.0f;
    float maxGyroMean = 0.0f;
    float maxRhythmicity = 0.0f;

    std::cout << "\nRecording: " << path << "\n";

    std::cout << "Original sample rate: "
              << sourceRate << " Hz\n";

    std::cout << "Original samples: "
              << rawSamples.size() << "\n";

    std::cout << "Downsampled samples: "
              << samples.size() << "\n";

    if (intervals.back() > medianInterval * 1.5) {
        std::cout << "WARNING: Irregular sampling gaps\n";
    }

    // Analyze a 2-second window every 0.5 seconds
    for (size_t start = 0;
         start + FEATURE_WINDOW_LEN <= samples.size();
         start += DETECTION_INTERVAL) {

        MotionFeatures features =
            extractFeatures(&samples[start]);

        DetectionResult result = detector.update(features);

        windows++;

        maxVariance = std::max(
            maxVariance, features.accelVariance
        );

        maxGyroMean = std::max(
            maxGyroMean, features.gyroMean
        );

        maxRhythmicity = std::max(
            maxRhythmicity, features.rhythmicity
        );

        if (result.candidate) {
            candidates++;

            std::cout
                << "  Candidate at "
                << (start + FEATURE_WINDOW_LEN - 1)
                   / (float)SAMPLE_RATE_HZ
                << " s"
                << " | Variance: " << features.accelVariance
                << " | Gyro: " << features.gyroMean
                << " | Rhythm: " << features.rhythmicity
                << " | Frequency: " << features.dominantFrequency
                << " Hz\n";
        }

        if (result.confirmed) {
            confirmed++;
        }

        if (result.newDetection) {
            detections++;

            std::cout << "  DETECTION at "
                      << (start + FEATURE_WINDOW_LEN - 1)
                         / (float)SAMPLE_RATE_HZ
                      << " s\n";
        }
    }

    std::cout
        << "Maximum accel variance: " << maxVariance << "\n"
        << "Maximum gyro mean: " << maxGyroMean << "\n"
        << "Maximum rhythmicity: " << maxRhythmicity << "\n"
        << "Total windows: " << windows << "\n"
        << "Candidate windows: " << candidates << "\n"
        << "Confirmed windows: " << confirmed << "\n"
        << "Detection events: " << detections << "\n";

    if (expectNone && detections > 0) {
        std::cout << "FAIL: Unexpected detection\n";
        return false;
    }

    std::cout << "PASS\n";

    return true;
}

int main(int argc, char* argv[]) {
    bool expectNone = false;
    int firstFile = 1;

    if (argc > 1 && std::string(argv[1]) == "--expect-none") {
        expectNone = true;
        firstFile = 2;
    }

    if (argc <= firstFile) {
        std::cerr
            << "Usage: test_recordings [--expect-none] file.csv ...\n";
        return 1;
    }

    bool allPassed = true;

    for (int i = firstFile; i < argc; i++) {
        if (!testRecording(argv[i], expectNone)) {
            allPassed = false;
        }
    }

    std::cout << "\n"
              << (allPassed ? "ALL TESTS PASSED" : "TESTS FAILED")
              << "\n";

    return allPassed ? 0 : 1;
}
