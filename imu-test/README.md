# IMU Test – SynapSense

Test code, recordings and detection thresholds for the IMU on the XIAO nRF52840 Sense.

## Files
- `platformio.ini` – PlatformIO setup
- `src/main.cpp` – test sketch, prints accel + gyro over USB at 100 Hz
- `data/imu_tool.py` – records and analyzes data
- `wearing_test.xlsx` – all recordings (one sheet per activity)

## Setup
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

## Sensor results
- Ranges: ±16 g, ±2000 °/s (no clipping in any test)
- Axes: +X away from USB · +Y toward 5V/GND/3V3 pins · +Z out of the shield side
- Accel offsets: X +0.003 g, Y −0.014 g, Z +0.022 g
- Gyro bias: X +1.3, Y −3.5, Z −0.9 °/s (small, optional to remove)

## Detection rule (5 s windows @ 50 Hz, checked every 1 s)
A window is **seizure-like** if ALL are true:
- gyro RMS > 150 °/s
- dominant gyro frequency ≥ 2.5 Hz (count zero crossings on the most active gyro axis)
- rhythmicity ≥ 0.5
- accel RMS (|a| − 1 g) > 0.3 g

Trigger the pre-alert after ~5 seizure-like windows in a row (~10 s).

| Activity | Gyro RMS (°/s) | Freq (Hz) | Flagged |
|---|---|---|---|
| sitting | 3–74 | – | 0/56 |
| typing | 23–68 | – | 0/56 |
| walking | 44–95 | 1.0–3.8 | 0/56 |
| brushing | 46–102 | 1.0–4.4 | 0/56 |
| clapping | 104–139 | 3.2–3.6 | 0/56 |
| running | 115–224 | 1.0–1.6 | 0/56 |
| seizure_sim | 166–234 | 5.2–7.6 | 26/26 |
| seizure_strong | 178–317 | 5.0–7.2 | 21/26 |
| seizure_sim2 (weak) | 31–46 | – | 0/26 |

- Running is excluded by frequency; clapping by gyro
- Weak seizure not detected (expected)
- Data from 1 person with simulated seizures → starting point, not validated

## For imu.cpp
Before `imu.begin()`, add:
```cpp
#ifdef PIN_LSM6DS3TR_C_POWER
  pinMode(PIN_LSM6DS3TR_C_POWER, OUTPUT);
  digitalWrite(PIN_LSM6DS3TR_C_POWER, HIGH);
  delay(10);
#endif
  imu.settings.accelRange = 16;
  imu.settings.gyroRange  = 2000;
```
