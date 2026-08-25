#!/usr/bin/env python3
"""Generate a reproducible synthetic OpenRide dataset."""

from pathlib import Path

import numpy as np

from simulation import CHANNELS, make_dataset


ROOT = Path(__file__).resolve().parent
OUTPUT = ROOT / "data" / "synthetic_hits.npz"


def main():
    waveforms, features, labels = make_dataset(samples_per_class=500)
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    np.savez_compressed(
        OUTPUT,
        waveforms=waveforms,
        features=features,
        labels=labels,
        channels=np.asarray(CHANNELS),
        sample_rate_hz=8_000,
    )
    print(f"Saved {len(labels)} synthetic hits to {OUTPUT}")
    print(f"Waveforms: {waveforms.shape}; features: {features.shape}")


if __name__ == "__main__":
    main()
