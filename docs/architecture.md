---
title: "Architecture"
description: "Hardware and firmware architecture overview."
---

# Architecture

## Hardware

Indoor Air Quality Monitor (IAQM) slice. Integrates BME280 (temp/humidity/pressure), ENS160 (VOC/eCO2), MQ gas sensor, RTC, and microSD card logging with 1.8V regulator. Q3 and Q5 feed the gas sensors only while the Loaf's 12 V is up. R27 to R30 set +5V to 5.05 V, so that the sensors' heaters get 5.0 ± 0.1 V.

## Firmware

`firmware/` holds only a test sketch for the bench ([Testing](testing.md)). The product firmware is not
yet developed.
