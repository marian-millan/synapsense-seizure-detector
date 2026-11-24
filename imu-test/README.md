# IMU Test – SynapSense

Test code and calibration data for the IMU on the XIAO nRF52840 Sense.

## Files
- `platformio.ini` – PlatformIO setup
- `src/main.cpp` – prints accel + gyro over USB at 100 Hz
- `data/imu_tool.py` – records and analyzes data
- `data/*.csv` – recordings

## Setup
Use this `platformio.ini`:
```ini
[env:seeed_xiao_nrf52840_sense]
platform = https://github.com/Seeed-Studio/platform-seeedboards.git
board = seeed-xiao-afruitnrf52-nrf52840-sense
framework = arduino
lib_deps =
    seeed-studio/Seeed Arduino LSM6DS3@^2.0.5
monitor_speed = 115200
```
⚠️ The board **must** end in `-sense`, otherwise the IMU won't start (red LED blinks).

## Results
**Settings:** 100 Hz, ±16 g, ±2000 °/s, no clipping

**Axis directions:**
- +X → away from USB port
- +Y → toward 5V/GND/3V3 pins
- +Z → out of the shield side

**Accel offsets (subtract):** X +0.003 g, Y −0.014 g, Z +0.022 g

**Gyro bias (subtract):** X +1.3, Y −3.5, Z −0.9 °/s
→ Better: recalibrate at startup by averaging 1–2 s while still.

**Tilt:**
```c
roll  = atan2(ay, az) * 180/PI;
pitch = atan2(-ax, sqrt(ay*ay + az*az)) * 180/PI;
```

## To do
- [ ] Wrist activity tests for detection thresholds
