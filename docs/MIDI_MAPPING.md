# Ride MIDI mapping

## EZdrummer 3 target

Toontrack documents four EZdrummer 3 ride articulations: Bow Tip, Bell, Edge,
and Muted Hit. The EZdrummer 3 Main Room standard layout includes the following
direct mappings used as editable firmware defaults:

| Articulation | Default note |
| --- | ---: |
| Bow Tip | 29 |
| Edge | 52 |
| Bell | 53 |
| Muted Hit | 54 |

The standard layout contains additional accepted mappings for some ride
articulations. E-drum presets can also map module-specific input notes, so the
firmware must keep all values editable and testing must use EZdrummer's MIDI
In/E-Drums analyzer and MIDI Learn facilities.

## Positional sensing

Toontrack states that EZdrummer 3 supports positional sensing on the snare.
Superior Drummer 3 extends positional sensing to the ride. Therefore the
initial OpenRide/EZdrummer path sends discrete Bell, Bow, or Edge notes and no
continuous positional CC.

TinyML, if adopted, classifies the physical strike before MIDI emission. It
does not change the discrete EZdrummer articulation protocol.

## Sources

- Toontrack, “Using e-drums with EZdrummer 3 & Superior Drummer 3”:
  https://www.toontrack.com/blog/using-e-drums-with-ezdrummer-3-superior-drummer-3/
- Toontrack, “EZdrummer 3 Main Room MIDI Mapping Layout”:
  https://cdn.toontrack.com/app/uploads/pdf/EZD3_standard_layout.pdf
- Toontrack, “How to program drums”:
  https://www.toontrack.com/blog/how-to-program-drums/
