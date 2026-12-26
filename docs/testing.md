---
title: "Testing"
description: "Test procedures and results."
---

# Testing

The board is not built, so nothing has been measured.

## First power-up

1. Before any power, with a meter from pin 1 of U1:
   - to +5V (Nano pin 5V): about 4 ohm. About 8 ohm means R27 or R29 is open, near 0 that one is
     shorted. More than 9 ohm: do not switch on, +5V could rise far above 5 V.
   - to GND: well above 100 ohm once the capacitors have charged. Near 0: do not switch on.
2. Without the Nano and the gas sensors: 12 V on J2, current-limited to 0.2 A. +5V reads 5.00 to 5.15 V
   (with little load U1 runs up to 1 % high).
3. With this Slice alone on the Loaf and nothing on its outputs: USB in, then switch the 12 V on,
   with an oscilloscope on +5V. The peak stays under 5.5 V. This once: normally switch the Loaf on
   first.

## Gas sensors

The limits are the makers': Winsen's manuals for the MQ-8 (version 1.3), MQ-136 and MQ-137
(version 1.4), and Hanwei's MQ-7 sheet of 2007.

1. All four sensors fitted, warm, D8 LOW: 4.90 to 5.10 V between pins 2 and 5 of each. Measure at the
   sensor's own pins. My calculation gives 4.91 to 5.09 V.
2. D8 HIGH: 1.30 to 1.50 V between pins 2 and 5 of U5.
3. Before any calibration, preheat for 48 h or more: 72 h after one to six months of storage, 168 h
   after longer.
4. MQ-7: run the cycle of 60 s LOW and 90 s HIGH on D8 all that time. Read A0 at the end of the 90 s.
