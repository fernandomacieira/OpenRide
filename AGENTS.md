# OpenRide Development Guide

## Objective

Develop an open-source ESP32-S3 electronic ride cymbal with Bell, Bow, and Edge
classification, capacitive choke detection, web configuration, and native USB
MIDI.

## Candidate hardware

- ESP32-S3 DevKitC-1 N16R8;
- low-volume metal ride prototype;
- five-channel piezo-conditioning PCB derived from the OpenSnare platform;
- up to five piezo sensors;
- capacitive edge electrode for choke detection.

None of the OpenRide sensor positions, ADC assignments, trigger parameters, or
conditioning channels is hardware-validated. Do not describe candidates as
confirmed and do not invent missing assignments.

## Working guidelines

1. Read `README.md`, `ROADMAP.md`, and `CHANGELOG.md` before changes.
2. Preserve the current laboratory candidate unless a change explicitly
   replaces it.
3. Keep code, documentation, UI text, and serial messages in English.
4. Keep acquisition non-blocking and avoid dynamic allocation in sampling
   paths.
5. Collect labeled physical data before adding TinyML.
6. Compare TinyML against a deterministic baseline and held-out test data.
7. Never commit credentials, personal networks, datasets containing personal
   information, or build artifacts.
8. Distinguish reviewed, compiled, uploaded, and hardware-validated work.

## Validation

For firmware changes, compile with Arduino IDE 2 and record warnings. When the
hardware becomes available, validate flash/PSRAM, setup Wi-Fi, web pages,
`/ping`, USB MIDI, each sensor channel, and choke behavior. Never describe
untested code as hardware-validated.
