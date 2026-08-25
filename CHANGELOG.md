# Changelog

## [Unreleased]

### Added

- added a host-side TinyML playground with reproducible five-channel synthetic
  strikes, waveform plots, scale-resistant feature extraction, a
  dominant-sensor baseline, and logistic-regression evaluation;
- added easy, medium, and hard synthetic scenarios with command-line dataset
  selection;
- created the independent OpenRide repository and initial project structure;
- migrated `OpenRide_Lab_Network_MIDI_v0_1_0` from its temporary OpenSnare
  laboratory location;
- added separate sensor-layout, MIDI-mapping, and dataset plans;
- added an OpenRide-branded three-zone simulator with editable Bell, Bow Tip,
  Edge, and Muted Hit notes;
- added a provisional one-shot capacitive choke path and P1 piezo engine.

### Compiled

- compiled `OpenRide_Lab_Network_MIDI_v0_1_0` with Arduino-ESP32 3.3.11,
  ESP32-S3, 16 MB flash, OPI PSRAM, and USB-OTG mode without reported warnings;
  build size was 1,101,435 bytes of flash and 83,692 bytes of global memory.

### Hardware validation

- none; the dedicated ESP32-S3 and five-channel PCB have not arrived.
