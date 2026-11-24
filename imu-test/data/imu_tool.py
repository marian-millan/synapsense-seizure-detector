"""SynapSense IMU tool: record CSV from the board, then summarize recordings.

  pip install pyserial numpy matplotlib

  Record (close the PlatformIO serial monitor first):
    python imu_tool.py log COM5 rest.csv --seconds 30
  Analyze:
    python imu_tool.py analyze rest.csv walking.csv shaking.csv
"""
import argparse, csv, time
import numpy as np


def log(port, out, seconds):
    import serial
    ser = serial.Serial(port, 115200, timeout=1)
    time.sleep(0.5)
    ser.reset_input_buffer()
    print(f"Recording {seconds}s to {out} ... start the activity now")
    end = time.time() + seconds
    n = 0
    with open(out, "w", newline="") as f:
        f.write("t_ms,ax,ay,az,gx,gy,gz\n")
        while time.time() < end:
            line = ser.readline().decode(errors="ignore").strip()
            if not line or line.startswith(("#", "t_ms")) or line.count(",") != 6:
                continue
            f.write(line + "\n")
            n += 1
    print(f"Done: {n} samples")


def load(path):
    d = np.genfromtxt(path, delimiter=",", names=True)
    return {k: d[k] for k in d.dtype.names}


def dominant_freq(x, fs, fmin=0.5, fmax=15):
    x = x - x.mean()
    spec = np.abs(np.fft.rfft(x * np.hanning(len(x))))
    f = np.fft.rfftfreq(len(x), 1 / fs)
    band = (f >= fmin) & (f <= fmax)
    if not band.any() or spec[band].sum() == 0:
        return 0.0, 0.0
    i = np.argmax(spec[band])
    # rhythmicity: share of band energy near the peak (1 = pure sine, low = random)
    p = spec[band] ** 2
    peak = np.abs(f[band] - f[band][i]) <= 0.5
    return f[band][i], p[peak].sum() / p.sum()


def analyze(paths):
    rows = []
    for path in paths:
        d = load(path)
        t = d["t_ms"] / 1000
        dt = np.diff(t)
        fs = 1 / np.median(dt)
        a = np.vstack([d["ax"], d["ay"], d["az"]]).T
        g = np.vstack([d["gx"], d["gy"], d["gz"]]).T
        amag = np.linalg.norm(a, axis=1)
        gmag = np.linalg.norm(g, axis=1)
        dyn = amag - 1.0                          # remove gravity (approx.)
        # frequency on the most-active axis (magnitude would double the frequency)
        f_dom, rhythm = dominant_freq(a[:, np.argmax(a.std(axis=0))], fs)
        mean_a = a.mean(axis=0)
        # inclination of each axis from horizontal (only meaningful when still)
        tilt = np.degrees(np.arcsin(np.clip(mean_a / np.linalg.norm(mean_a), -1, 1)))
        rows.append({
            "file": path,
            "fs_Hz": round(fs, 1),
            "max_gap_ms": round(dt.max() * 1000, 1),
            "ax_mean": round(mean_a[0], 3), "ay_mean": round(mean_a[1], 3),
            "az_mean": round(mean_a[2], 3),
            "tiltX_deg": round(tilt[0], 1), "tiltY_deg": round(tilt[1], 1),
            "tiltZ_deg": round(tilt[2], 1),
            "acc_noise_std_g": round(amag.std(), 4),
            "gyro_bias_dps": "/".join(f"{v:.2f}" for v in g.mean(axis=0)),
            "acc_rms_dyn_g": round(np.sqrt((dyn ** 2).mean()), 3),
            "acc_p2p_g": round(amag.max() - amag.min(), 2),
            "acc_max_g": round(np.abs(a).max(), 2),
            "gyro_rms_dps": round(np.sqrt((gmag ** 2).mean()), 1),
            "gyro_max_dps": round(np.abs(g).max(), 0),
            "dom_freq_Hz": round(f_dom, 2),
            "rhythmicity": round(rhythm, 2),
            "clipped": bool((np.abs(a) > 15.5).any() or (np.abs(g) > 1990).any()),
        })
        plot(path, t, amag, gmag)

    keys = list(rows[0].keys())
    with open("summary.csv", "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=keys)
        w.writeheader()
        w.writerows(rows)
    show = ["file", "fs_Hz", "acc_rms_dyn_g", "acc_p2p_g", "gyro_rms_dps",
            "dom_freq_Hz", "rhythmicity", "clipped"]
    print("  ".join(f"{k:>14}" for k in show))
    for r in rows:
        print("  ".join(f"{str(r[k]):>14}" for k in show))
    print("\nFull table (tilt, noise, bias, max values) saved to summary.csv")


def plot(path, t, amag, gmag):
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        return
    fig, ax = plt.subplots(2, 1, figsize=(10, 5), sharex=True)
    ax[0].plot(t - t[0], amag, lw=0.8); ax[0].set_ylabel("|accel| (g)")
    ax[1].plot(t - t[0], gmag, lw=0.8, color="tab:orange"); ax[1].set_ylabel("|gyro| (dps)")
    ax[1].set_xlabel("time (s)"); ax[0].set_title(path)
    fig.tight_layout(); fig.savefig(path.rsplit(".", 1)[0] + ".png", dpi=120)
    plt.close(fig)


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    sub = p.add_subparsers(dest="cmd", required=True)
    l = sub.add_parser("log"); l.add_argument("port"); l.add_argument("out")
    l.add_argument("--seconds", type=float, default=30)
    a = sub.add_parser("analyze"); a.add_argument("files", nargs="+")
    args = p.parse_args()
    log(args.port, args.out, args.seconds) if args.cmd == "log" else analyze(args.files)