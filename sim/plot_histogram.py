import sys
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

log_path  = sys.argv[1] if len(sys.argv) > 1 else "/workspace/a3_sim/cache_misses.log"
out_png   = sys.argv[2] if len(sys.argv) > 2 else "/workspace/a3_sim/inter_cache_miss_histogram.png"
cache_lbl = sys.argv[3] if len(sys.argv) > 3 else "32K (64:8:64)"

timestamps = []
with open(log_path, "r") as f:
    for line in f:
        parts = line.strip().split()
        if len(parts) == 5 and parts[2] == "miss":
            timestamps.append(int(parts[4]))

dt = np.diff(np.array(timestamps, dtype=np.int64))
mean_dt = dt.mean()
lam = 1.0 / mean_dt

zoom_max = 100
dt_zoom = dt[dt <= zoom_max]
weights = np.ones(len(dt_zoom)) / len(dt)
bins = np.arange(0, zoom_max + 2) - 0.5

fig, ax = plt.subplots(figsize=(7.5, 4.8))
ax.hist(dt_zoom, bins=bins, weights=weights, color="#1f77b4", edgecolor="none",
        label="Measured D$ misses")

ax.set_title(f"MESS ptr_chase Inter-Cache-Miss Time ({cache_lbl} D$ @ 1 GHz)")
ax.set_xlabel("Inter-arrival time (cycles = ns @ 1 GHz)")
ax.set_ylabel("Probability")
ax.set_xlim(0, zoom_max)
ax.legend()
ax.grid(axis="y", linestyle="--", alpha=0.4)

plt.tight_layout()
plt.savefig(out_png, dpi=200)
print(f"Total misses: {len(timestamps)} | Mean dt: {mean_dt:.2f} cycles | Saved: {out_png}")
