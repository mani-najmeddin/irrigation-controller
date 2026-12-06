import csv
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt


def load(path):
    t, moisture, pump, state = [], [], [], []
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            t.append(float(row["time_s"]) / 3600.0)
            moisture.append(float(row["moisture"]))
            pump.append(int(row["pump"]))
            state.append(int(row["state"]))
    return t, moisture, pump, state


def main(csv_path, png_path):
    t, moisture, pump, state = load(csv_path)

    fig, (ax1, ax2) = plt.subplots(
        2, 1, figsize=(10, 6), sharex=True, gridspec_kw={"height_ratios": [3, 1]}
    )

    ax1.plot(t, moisture, color="#1f6f8b", linewidth=1.4, label="soil moisture")
    ax1.axhline(30, color="#c0392b", linestyle="--", linewidth=1, label="dry threshold (30 %)")
    ax1.axhline(55, color="#2e7d32", linestyle="--", linewidth=1, label="wet threshold (55 %)")

    fault_times = [x for x, s in zip(t, state) if s == 2]
    if fault_times:
        ax1.axvline(fault_times[0], color="black", linestyle=":", linewidth=1.2)
        ax1.annotate(
            "fault: no response",
            xy=(fault_times[0], 8),
            xytext=(fault_times[0] - 1.35, 8),
            fontsize=9,
        )

    ax1.set_ylabel("moisture [%]")
    ax1.set_ylim(0, 100)
    ax1.grid(alpha=0.3)
    ax1.legend(loc="upper right", fontsize=8)
    ax1.set_title("Irrigation controller, 6 hour simulation")

    ax2.fill_between(t, pump, step="post", color="#1f6f8b", alpha=0.7)
    ax2.set_ylabel("pump")
    ax2.set_yticks([0, 1])
    ax2.set_yticklabels(["off", "on"])
    ax2.set_xlabel("time [h]")
    ax2.grid(alpha=0.3)

    fig.tight_layout()
    fig.savefig(png_path, dpi=140)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
