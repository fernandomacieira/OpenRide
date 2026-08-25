#!/usr/bin/env python3
"""Generate a reproducible synthetic OpenRide dataset."""

import argparse
from pathlib import Path

import numpy as np

from simulation import CHANNELS, make_dataset


ROOT = Path(__file__).resolve().parent
def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--difficulty", choices=("easy", "medium", "hard"), default="easy")
    parser.add_argument("--samples-per-class", type=int, default=500)
    parser.add_argument("--seed", type=int, default=42)
    parser.add_argument("--output", type=Path)
    return parser.parse_args()


def main():
    args = parse_args()
    output = args.output or ROOT / "data" / f"synthetic_{args.difficulty}.npz"
    waveforms, features, labels = make_dataset(
        samples_per_class=args.samples_per_class,
        seed=args.seed,
        difficulty=args.difficulty,
    )
    output.parent.mkdir(parents=True, exist_ok=True)
    np.savez_compressed(
        output,
        waveforms=waveforms,
        features=features,
        labels=labels,
        channels=np.asarray(CHANNELS),
        sample_rate_hz=8_000,
        difficulty=args.difficulty,
    )
    print(f"Saved {len(labels)} {args.difficulty} synthetic hits to {output}")
    print(f"Waveforms: {waveforms.shape}; features: {features.shape}")


if __name__ == "__main__":
    main()
