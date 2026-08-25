# Dataset plan

## Objective

Determine whether synchronized signals from the five candidate piezos can
classify Bell, Bow, and Edge strikes more accurately than deterministic rules,
without unacceptable musical latency.

## Capture requirements

Each event should contain:

- one consistently timed waveform window from every connected channel;
- the intended articulation label;
- approximate angular and radial strike region;
- strike-strength category;
- session identifier and mechanical configuration identifier;
- clipping, touch, and invalid-event flags.

Exact sample rate, window duration, ADC GPIOs, and trigger thresholds remain
pending hardware measurements.

## Initial strike coverage

- Bell, Bow, and Edge;
- weak, medium, and strong strikes;
- positions near 3h, 4h30, 6h, 7h30, and 9h;
- transitions between Bell/Bow and Bow/Edge;
- repeated strikes and alternating articulations;
- multiple sessions after removing and reinstalling the ride.

## Evaluation order

1. Inspect waveforms and channel saturation.
2. Establish amplitude-ratio and timing-feature baselines.
3. Evaluate simple classifiers on held-out sessions.
4. Train a compact TinyML candidate only if the dataset justifies it.
5. Compare accuracy, latency, memory, and failure modes.

Train/test splitting must be session-aware so nearly identical consecutive
strikes do not appear on both sides of the evaluation.
