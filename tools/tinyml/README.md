# OpenRide TinyML playground

This host-side laboratory teaches the classification pipeline before physical
five-channel captures exist. Its synthetic waveforms are deliberately simple
and must not be treated as evidence of physical ride accuracy.

## Setup

From the repository root:

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install -r tools/tinyml/requirements.txt
```

## First experiment

```bash
python tools/tinyml/generate_dataset.py --difficulty easy
python tools/tinyml/visualize_hits.py --dataset tools/tinyml/data/synthetic_easy.npz
python tools/tinyml/train_baseline.py --dataset tools/tinyml/data/synthetic_easy.npz
```

Repeat with `medium` and `hard` to increase crosstalk, channel-gain variation,
noise, and clipping. Run any command with `--help` to see all options.

Generated datasets and reports are ignored by Git. The experiment compares a
dominant-sensor rule with logistic regression using peak ratios, energy ratios,
and relative arrival times. TensorFlow is intentionally deferred until this
baseline is understood.
