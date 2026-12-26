---
title: "Changelog"
description: "Hardware and firmware revision history."
---

# Changelog

## Hardware

### Unreleased
- The gas sensors' heaters get 4.91 to 5.09 V, in place of 4.84 to 5.05 V, as their sheets ask for:
  R27 and R28 raise +5V to 5.04 V, Q5 stands in parallel with Q3, and some copper is wider.
- R9, the MQ-7's load, is 10k in place of 4.7k.

### v0.1.0 (initial)
- Initial schematic and PCB layout
- BME280, ENS160, MQ gas sensor, RTC, microSD sub-circuits
- 1.8V regulator for ENS160
