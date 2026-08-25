#!/usr/bin/env python3
"""Train and evaluate a simple deterministic baseline and logistic model."""

import argparse
from pathlib import Path

import matplotlib.pyplot as plt
import numpy as np
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import ConfusionMatrixDisplay, accuracy_score, classification_report
from sklearn.model_selection import train_test_split
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler

from simulation import CLASSES


ROOT = Path(__file__).resolve().parent
def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dataset", type=Path, default=ROOT / "data" / "synthetic_easy.npz")
    parser.add_argument("--output", type=Path)
    return parser.parse_args()


def dominant_sensor_baseline(features):
    dominant = np.argmax(features[:, :5], axis=1)
    return np.where(dominant == 0, "bell", np.where(dominant == 4, "edge", "bow"))


def main():
    args = parse_args()
    if not args.dataset.exists():
        raise SystemExit(f"Dataset missing: {args.dataset}")
    output = args.output or ROOT / "reports" / f"confusion_{args.dataset.stem}.png"
    data = np.load(args.dataset)
    features, labels = data["features"], data["labels"]
    train_x, test_x, train_y, test_y = train_test_split(
        features, labels, test_size=0.25, random_state=7, stratify=labels
    )

    baseline = dominant_sensor_baseline(test_x)
    print(f"Dominant-sensor accuracy: {accuracy_score(test_y, baseline):.3f}")

    model = make_pipeline(
        StandardScaler(), LogisticRegression(max_iter=2_000, random_state=7)
    )
    model.fit(train_x, train_y)
    prediction = model.predict(test_x)
    print(f"Logistic-regression accuracy: {accuracy_score(test_y, prediction):.3f}")
    print(classification_report(test_y, prediction, labels=CLASSES, digits=3))

    ConfusionMatrixDisplay.from_predictions(
        test_y, prediction, labels=CLASSES, normalize="true", cmap="Blues"
    )
    plt.title("Synthetic held-out confusion matrix")
    plt.tight_layout()
    output.parent.mkdir(parents=True, exist_ok=True)
    plt.savefig(output, dpi=160)
    print(f"Saved confusion matrix to {output}")


if __name__ == "__main__":
    main()
