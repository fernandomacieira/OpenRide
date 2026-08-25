# OpenRide

OpenRide is an open-source ESP32-S3 electronic ride cymbal experiment. Its
initial objective is to classify bell, bow, and edge strikes from several piezo
sensors, provide capacitive choke detection, and send native USB MIDI to drum
software such as EZdrummer 3.

The project is intentionally separate from OpenSnare. The projects may share
proven infrastructure later, but their mechanics, sensor datasets, trigger
classification, and validation histories remain independent.

## Current status

The current firmware candidate is
`firmware/OpenRide_Lab_Network_MIDI_v0_1_0/`.

It has been source-reviewed and compiled with Arduino-ESP32 3.3.11. It has not
been uploaded to an OpenRide ESP32-S3, connected to the five-channel PCB, or
validated on the physical ride.

Implemented laboratory behavior:

- `OpenRide-Setup` access point and `openride.local` mDNS name;
- responsive Bell, Bow, and Edge screen simulator;
- editable Bell, Bow Tip, Edge, and Muted Hit MIDI notes;
- native USB MIDI identity named OpenRide;
- provisional capacitive choke input on GPIO 7;
- provisional single-piezo P1 engine inherited from the OpenSnare laboratory.

TinyML is not implemented. It will be evaluated only after synchronous,
labeled, physical strike data exist.

## Repository structure

```text
OpenRide/
├── firmware/       ESP32-S3 laboratory firmware
├── hardware/       OpenRide electrical and mechanical decisions
├── docs/           Sensor, MIDI, and dataset plans
├── tools/          Future capture and training utilities
├── AGENTS.md       Development constraints
├── CHANGELOG.md    Reviewed and validated project history
└── ROADMAP.md      Capability milestones
```

## MIDI direction

EZdrummer 3 uses discrete ride articulations rather than continuous ride
positional sensing. The initial direct-mapping defaults are Bow Tip 29, Edge
52, Bell 53, and Muted Hit 54; every value remains editable. See
`docs/MIDI_MAPPING.md` for scope and evidence.

## License

The project license has not yet been selected.
