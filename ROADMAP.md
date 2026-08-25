# Roadmap

Milestones describe capability, not hardware validation. A hardware milestone
is complete only after its physical test results are recorded.

## Mark 1 — Firmware foundation

- [x] create a separate OpenRide repository;
- [x] adapt the OpenSnare laboratory foundation to OpenRide naming;
- [x] add a Bell, Bow, and Edge screen simulator;
- [x] compile the initial ESP32-S3 candidate;
- [ ] upload to the dedicated OpenRide ESP32-S3;
- [ ] validate Wi-Fi, OLED, `/ping`, and native USB MIDI.

## Mark 2 — MIDI articulations

- [ ] validate Bell, Bow Tip, Edge, and Muted Hit in EZdrummer 3;
- [ ] validate the editable mapping and MIDI Learn workflow;
- [ ] validate capacitive choke timing and semantics;
- [ ] record mappings for other supported drum software only after testing.

## Mark 3 — Sensor platform

- [ ] assemble and inspect the five-channel conditioning PCB;
- [ ] validate one channel before connecting the remaining channels;
- [ ] select and document five ADC-capable GPIOs;
- [ ] validate the crosstalk, clipping, noise, and timing of all channels;
- [ ] validate the proposed five-piezo mechanical geometry.

## Mark 4 — Zone classifier

- [ ] capture synchronized, labeled waveforms;
- [ ] establish deterministic Bell/Bow/Edge baselines;
- [ ] measure held-out accuracy and latency;
- [ ] evaluate a compact TinyML classifier against the baseline;
- [ ] choose the simplest classifier that meets measured requirements.

## Future stages

- [ ] calibrate velocity and retrigger behavior;
- [ ] persist trigger presets;
- [ ] add live multichannel diagnostics;
- [ ] document mechanical assembly;
- [ ] evaluate a shared OpenTrigger library only after common behavior is
  proven in both OpenRide and OpenSnare.
