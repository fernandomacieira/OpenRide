#!/usr/bin/env python3
"""Plot one synthetic strike from each articulation."""

from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np

from simulation import CHANNELS, CLASSES


ROOT = Path(__file__).resolve().parent
DATASET = ROOT / "data" / "synthetic_hits.npz"
OUTPUT = ROOT / "reports" / "example_hits.png"


def main():
    if not DATASET.exists():
        raise SystemExit("Dataset missing. Run generate_dataset.py first.")
    data = np.load(DATASET)
    labels = data["labels"]
    waveforms = data["waveforms"]
    sample_rate = int(data["sample_rate_hz"])
    time_ms = np.arange(waveforms.shape[2]) * 1_000 / sample_rate

    figure, axes = plt.subplots(len(CLASSES), 1, figsize=(11, 8), sharex=True)
    for axis, label in zip(axes, CLASSES):
        hit = waveforms[np.flatnonzero(labels == label)[0]]
        for channel_name, signal in zip(CHANNELS, hit):
            axis.plot(time_ms, signal, label=channel_name, linewidth=1.1)
        axis.set_title(f"Synthetic {label} strike")
        axis.set_ylabel("Normalized amplitude")
        axis.grid(alpha=0.2)
    axes[0].legend(ncol=len(CHANNELS), fontsize=8)
    axes[-1].set_xlabel("Time (ms)")
    figure.tight_layout()
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(OUTPUT, dpi=160)
    print(f"Saved plot to {OUTPUT}")


if __name__ == "__main__":
    main()
