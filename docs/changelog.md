---
title: "Changelog"
description: "Hardware and firmware revision history."
---

# Changelog

## Hardware

### Unreleased
- The gas sensors' heaters get 4.91 to 5.09 V, in place of 4.84 to 5.05 V, as their sheets ask for:
  R27 to R30 raise +5V to 5.05 V, Q5 stands in parallel with Q3, and some copper is wider.
- R9, the MQ-7's load, is 10k in place of 4.7k.
- The clock's supply falls slowly enough for the DS3234: R15 is now 220 ohm in series with it, with
  C21 and C22 (22 µF each) behind it. The unused SQW output has lost its pull-up.
- R31 (100k) keeps the clock deselected until the Nano drives D10.
- The tracks SS and CLK no longer run under the DS3234 on its own side of the board.

### v0.1.0 (initial)
- Initial schematic and PCB layout
- BME280, ENS160, MQ gas sensor, RTC, microSD sub-circuits
- 1.8V regulator for ENS160

## Firmware

### Unreleased
- A bench test sketch in `firmware/`, for the steps of the [testing page](testing.md).
