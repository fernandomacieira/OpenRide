# Hardware status

The first OpenRide prototype will reuse one five-channel piezo-conditioning PCB
from the OpenSnare hardware effort. The physical board has been ordered but has
not arrived or been electrically validated.

The board provides five generic conditioned outputs plus 3V3 and GND through a
seven-wire harness. The harness may be soldered directly to the unpopulated
through-holes of an ESP32-S3 DevKit, with mechanical strain relief. ADC GPIO
assignments remain pending and must not be inferred from the sensor layout.

Manufacturing sources are not duplicated here yet. They remain in OpenSnare
until the first assembled board is inspected and the shared-versus-forked
hardware strategy is decided.
