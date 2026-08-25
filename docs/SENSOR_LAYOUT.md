# Candidate sensor layout

## Proposed five-piezo geometry

Viewed from above with the playable arc at the bottom:

```text
                         12 o'clock
                         Bell piezo

             Bow 9h       Bow 6h       Bow 3h
                            |
                         Edge 6h
```

The three bow piezos occupy the intended playing semicircle rather than the
complete circumference. Positions 3h, 6h, and 9h are separated by 90 degrees.
The edge piezo shares the 6h radial axis with the middle bow piezo, providing a
direct radial comparison while the other two bow sensors help explain angular
variation.

This layout is a hypothesis, not a validated design. The ride must remain in a
repeatable orientation for a classifier trained on this geometry.

## Candidate channel roles

The five PCB channels remain electrically generic. Proposed roles are:

| Logical role | Physical candidate |
| --- | --- |
| Bell | Piezo beneath or mechanically coupled to the bell |
| Bow 3h | Piezo in the right-hand playable body region |
| Bow 6h | Piezo in the center of the playable body region |
| Bow 9h | Piezo in the left-hand playable body region |
| Edge 6h | Piezo closer to the perimeter on the Bow 6h axis |

No CH1-CH5 assignment is made until cable routing and assembled-PCB tests are
available.

## Capacitive choke

GPIO 7 is retained only as a candidate for a separate capacitive edge
electrode. Electrode material, coverage, baseline stability, thresholds, and
interaction with the surface coating require physical validation.
