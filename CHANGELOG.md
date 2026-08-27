# Changelog

## [Unreleased]

### Added

- adapted the OLED network screen for a yellow/blue panel, using the top band
  for the SSID and signal indicator and the lower band for access details;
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
  the bicolor-layout build used 1,102,015 bytes of flash and 83,692 bytes of
  global memory.

### Uploaded

- identified an ESP32-S3 revision 0.2 with 8 MB embedded PSRAM and uploaded the
  laboratory firmware successfully through its USB-UART COM port; all written
  regions passed hash verification.

### Hardware validation

- upload only; OLED, Wi-Fi, web, USB MIDI, sensors, and choke remain untested.
