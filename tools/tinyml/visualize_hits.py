#!/usr/bin/env python3
"""Plot one synthetic strike from each articulation."""

import argparse
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np

from simulation import CHANNELS, CLASSES


ROOT = Path(__file__).resolve().parent
def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dataset", type=Path, default=ROOT / "data" / "synthetic_easy.npz")
    parser.add_argument("--output", type=Path)
    return parser.parse_args()


def main():
    args = parse_args()
    if not args.dataset.exists():
        raise SystemExit(f"Dataset missing: {args.dataset}")
    output = args.output or ROOT / "reports" / f"example_{args.dataset.stem}.png"
    data = np.load(args.dataset)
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
    output.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(output, dpi=160)
    print(f"Saved plot to {output}")


if __name__ == "__main__":
    main()
