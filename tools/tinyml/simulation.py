"""Synthetic five-channel ride strike generator for pipeline experiments."""

from __future__ import annotations

from dataclasses import dataclass

import numpy as np


CHANNELS = ("bell", "bow_3h", "bow_6h", "bow_9h", "edge")
CLASSES = ("bell", "bow", "edge")


@dataclass(frozen=True)
class SimulationConfig:
    sample_rate_hz: int = 8_000
    sample_count: int = 128
    difficulty: str = "easy"


DIFFICULTY = {
    "easy": {"separation": 1.00, "gain_sigma": 0.16, "noise": 0.012, "clip": 0.00},
    "medium": {"separation": 0.68, "gain_sigma": 0.28, "noise": 0.028, "clip": 0.12},
    "hard": {"separation": 0.42, "gain_sigma": 0.42, "noise": 0.055, "clip": 0.28},
}


def _base_coupling(label: str, rng: np.random.Generator) -> np.ndarray:
    if label == "bell":
        return np.array([1.0, 0.28, 0.34, 0.27, 0.18])
    if label == "edge":
        return np.array([0.16, 0.34, 0.58, 0.34, 1.0])
    position = rng.uniform(-1.0, 1.0)
    distances = np.abs(np.array([-1.0, 0.0, 1.0]) - position)
    body = 0.28 + 0.72 * np.exp(-1.8 * distances)
    return np.concatenate(([0.18], body, [0.25 + 0.18 * (1.0 - abs(position))]))


def simulate_hit(
    label: str,
    rng: np.random.Generator,
    config: SimulationConfig = SimulationConfig(),
) -> np.ndarray:
    """Return one synthetic strike as [channel, sample]."""
    if label not in CLASSES:
        raise ValueError(f"Unknown label: {label}")
    if config.difficulty not in DIFFICULTY:
        raise ValueError(f"Unknown difficulty: {config.difficulty}")

    profile = DIFFICULTY[config.difficulty]
    t = np.arange(config.sample_count) / config.sample_rate_hz
    coupling = _base_coupling(label, rng)
    common_coupling = np.full(len(CHANNELS), np.mean(coupling))
    separation = profile["separation"]
    coupling = separation * coupling + (1.0 - separation) * common_coupling
    coupling *= rng.lognormal(
        mean=0.0, sigma=profile["gain_sigma"], size=len(CHANNELS)
    )
    intensity = rng.uniform(0.35, 1.0)
    signals = np.empty((len(CHANNELS), config.sample_count), dtype=np.float32)

    for channel in range(len(CHANNELS)):
        delay = int(rng.integers(0, 5))
        frequency = rng.uniform(420.0, 920.0)
        decay = rng.uniform(55.0, 105.0)
        phase = rng.uniform(-0.2, 0.2)
        wave = np.sin(2.0 * np.pi * frequency * t + phase) * np.exp(-decay * t)
        wave += 0.35 * np.sin(2.0 * np.pi * frequency * 0.47 * t) * np.exp(-45.0 * t)
        wave[:delay] = 0.0
        wave = np.roll(wave, delay)
        polarity = rng.choice((-1.0, 1.0))
        noise = rng.normal(0.0, profile["noise"], config.sample_count)
        signal = polarity * intensity * coupling[channel] * wave + noise
        if rng.random() < profile["clip"]:
            limit = rng.uniform(0.22, 0.55)
            signal = np.clip(signal, -limit, limit)
        signals[channel] = signal

    return signals


def extract_features(signals: np.ndarray) -> np.ndarray:
    """Extract scale-resistant peak, energy, and timing features."""
    peaks = np.max(np.abs(signals), axis=1)
    energies = np.sum(signals * signals, axis=1)
    peak_ratios = peaks / (np.sum(peaks) + 1e-9)
    energy_ratios = energies / (np.sum(energies) + 1e-9)
    arrival = np.argmax(np.abs(signals) >= (0.25 * peaks[:, None]), axis=1)
    relative_arrival = (arrival - np.min(arrival)) / signals.shape[1]
    return np.concatenate((peak_ratios, energy_ratios, relative_arrival)).astype(np.float32)


def make_dataset(samples_per_class: int, seed: int = 42, difficulty: str = "easy"):
    rng = np.random.default_rng(seed)
    config = SimulationConfig(difficulty=difficulty)
    waveforms, features, labels = [], [], []
    for label in CLASSES:
        for _ in range(samples_per_class):
            hit = simulate_hit(label, rng, config)
            waveforms.append(hit)
            features.append(extract_features(hit))
            labels.append(label)
    order = rng.permutation(len(labels))
    return (
        np.asarray(waveforms)[order],
        np.asarray(features)[order],
        np.asarray(labels)[order],
    )
