# OpenRide Network, MIDI, and P1 Laboratory v0.1.0

This experimental sketch derives from
`lab/OpenSnare_Lab_Network_MIDI_v0_4_0` without changing the stable OpenSnare
firmware or its laboratory candidate.

## Included behavior

- OpenRide setup access point, mDNS name, USB MIDI identity, OLED text, serial
  messages, and responsive three-zone ride interface;
- Screen simulator with separate Bell, Bow Tip, and Edge zones;
- editable EZdrummer 3 notes for Bell, Bow Tip, Edge, and Muted Hit;
- capacitive choke candidate on GPIO 7: a touch transition after a ride hit
  sends the configured Muted Hit note once;
- persistent Screen/Piezo source, note, velocity, and MIDI-channel settings;
- the inherited non-blocking single-piezo engine provisionally exposed as P1
  on GPIO 4 and assigned to Bow Tip;
- persistent setup access point, home Wi-Fi, `/ping`, configuration page, OLED
  network display, and native USB MIDI inherited from OpenSnare v0.4.0.
- bicolor OLED layout with the network name and signal indicator in the top
  status band, plus OpenRide, IP, and access details below.

The initial direct-mapping defaults follow the EZdrummer 3 Main Room standard
layout: Bow Tip 29, Edge 52, Bell 53, and Muted Hit 54. EZdrummer e-drum presets
may accept other module-specific notes; all four values remain editable and can
also be assigned with MIDI Learn inside EZdrummer.

EZdrummer 3 exposes discrete ride articulations rather than continuous ride
positional sensing. Toontrack documents continuous positional sensing on the
ride as a Superior Drummer 3 capability. TinyML therefore remains a future
OpenRide input-classification layer that will choose Bell, Bow, or Edge before
the corresponding note is emitted.

Only P1 is integrated. It does not classify a physical ride zone. GPIO 4, the
threshold of 80 ADC counts, the 35 ms peak window, the 80 ms retrigger guard,
and the linear velocity mapping are inherited laboratory candidates. None has
been validated on the OpenRide hardware.

## Arduino IDE settings

| Setting | Value |
| --- | --- |
| Board | ESP32S3 Dev Module |
| USB Mode | USB-OTG (TinyUSB) |
| USB CDC On Boot | Disabled |
| Flash Size | 16MB (128Mb) |
| PSRAM | OPI PSRAM |
| Upload Mode | UART0 / Hardware CDC |

## Current validation state

- Source adaptation: completed.
- Arduino-ESP32 3.3.11 compile: completed without reported warnings.
- Build size: 1,102,015 bytes flash (35% of the selected 3 MB application
  partition); 83,692 bytes globals (25%).
- Upload to an ESP32-S3 revision 0.2 with 8 MB embedded PSRAM: completed.
- OLED, Wi-Fi, web, USB MIDI, and functional hardware testing: pending.
- PCB, five piezo inputs, zone classification, choke electrode, and trigger
  tuning: pending physical hardware.

## First validation sequence

1. Confirm OpenRide USB MIDI enumeration, setup network, `/`, `/config`, OLED,
   and `/ping` without connecting the piezo PCB.
2. In Screen mode, verify Bell, Bow Tip, Edge, and Muted Hit in EZdrummer 3.
3. Confirm GPIO 7 calibration and one-shot choke behavior.
4. After the PCB arrives, validate one conditioning channel before enabling P1.
5. Record idle noise, peaks, clipping, latency, false triggers, and retrigger
   behavior before changing any trigger constants.
