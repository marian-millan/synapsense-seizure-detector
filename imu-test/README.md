# IMU Test – SynapSense

Test code, recordings and detector tuning for the IMU on the XIAO nRF52840 Sense.

## Files
- `platformio.ini` – setup for the test sketch
- `src/main.cpp` – test sketch, prints accel + gyro over USB at 100 Hz
- `data/imu_tool.py` – records and analyzes data
- `data/*.csv` – recordings: 6 table positions + wrist activities
- `wearing_test.xlsx` – wrist recordings, one sheet per activity

## Setup (test sketch only)
```ini
[env:seeed_xiao_nrf52840_sense]
platform = https://github.com/Seeed-Studio/platform-seeedboards.git
board = seeed-xiao-afruitnrf52-nrf52840-sense
framework = arduino
lib_deps =
    seeed-studio/Seeed Arduino LSM6DS3@^2.0.5
monitor_speed = 115200
```
⚠️ The board **must** end in `-sense`, otherwise the IMU won't start.
The main project uses the mbed core instead (`seeed-xiao-mbed-nrf52840-sense`). Both work.

## Sensor results
- Ranges: ±16 g, ±2000 °/s (no clipping in any test; seizure test reached 1368 °/s)
- Axes: +X away from USB · +Y toward 5V/GND/3V3 pins · +Z out of the shield side
- Accel offsets: X +0.003 g, Y −0.014 g, Z +0.022 g
- Gyro bias: X +1.3, Y −3.5, Z −0.9 °/s (used in `imu.cpp` if startup calibration fails)

## Wrist recordings
Board on the wrist, 60 s per activity (30 s for seizures), 100 Hz:
sitting, typing, walking, running (in place), brushing teeth, clapping,
seizure_sim, seizure_strong (hard rhythmic shaking), seizure_sim2 (weak shaking).

## Detector tuning (`src/seizure_detector.cpp`)
The detector checks the last 2 s every 0.5 s. A window is **seizure-like** if ALL are true:

| Feature | Threshold | Was (placeholder) |
|---|---|---|
| Gyro mean | ≥ 150 °/s | 15 |
| Accel variance | ≥ 0.10 g² | 0.05 |
| Rhythmicity | ≥ 0.30 | 0.75 |
| Frequency | 3–8 Hz | 2–8 |
| Checks in a row | 6 (~4.5 s) | 4 |

Results of the real detector code on our recordings:

| Recording | Placeholder thresholds | New thresholds |
|---|---|---|
| sitting, typing, walking | no alarm | no alarm |
| running | 2 false alarms | no alarm |
| brushing | 2 false alarms | no alarm |
| clapping | 3 false alarms | no alarm |
| seizure_sim | missed | detected |
| seizure_strong | missed | detected (after 4.5 s) |
| seizure_sim2 (weak) | missed | missed (expected) |

- Clapping and brushing rotate too little (≤ 131 °/s); seizures 155–367 °/s
- Running rotates a lot but too slowly (2.4–2.8 Hz) → closest case
- Hand shaking is irregular on the accel axis (rhythm 0.2–0.6), so 0.75 blocked every seizure

**On the board (12/08):** confirmed on the wrist. Normal activities stayed green; hard rhythmic shaking triggered the pre-alert and the alert reached the phone.

## Re-run the tests on a laptop
From the main project folder:
```
g++ -std=c++17 -Iinclude tests/test_detector.cpp src/signal_processing.cpp src/seizure_detector.cpp -o test_detector
./test_detector

g++ -std=c++17 -Iinclude tests/test_recordings.cpp src/signal_processing.cpp src/seizure_detector.cpp -o test_recordings
./test_recordings --expect-none imu-test/data/sitting.csv imu-test/data/typing.csv imu-test/data/walking.csv imu-test/data/running.csv imu-test/data/brushing.csv imu-test/data/clapping.csv
./test_recordings imu-test/data/seizure_sim.csv imu-test/data/seizure_strong.csv
```

## Limitations
- One person, simulated seizures: a starting point, not validated
- Weak seizures can't be told apart from typing or brushing
- Running is close to the frequency cutoff; worth more testing
