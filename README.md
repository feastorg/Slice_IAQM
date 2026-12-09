# Industrial Air Quality Monitor (IAQM)

IAQM monitors air quality and raises an alarm. It carries four MQ-series
analog gas sensors (U2-U5; the fourth, U5, is drawn as an MQ-7 with a
heater switched between 1.8 V and 5 V), a Bosch BME280 for temperature,
humidity and pressure, a ScioSense ENS160 for TVOC, eCO2 and AQI, a
DS3234 real-time clock with a coin cell, a level-shifted microSD card
for logging, and an alarm buzzer. The sensor choices are listed in
[`hardware/README.md`](hardware/README.md).

**Board:** S, 70 × 100 mm · **MCU:** Arduino Nano ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_IAQM/)

## Connections

The bus socket on this board is J2. The gas sensors are board-mounted
parts, not connectors.

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J3 | (none) | microSD card slot, top edge, through the TXB0104 level shifter (U8) |
| BT1 | (none) | coin cell for the RTC (Keystone 3000 holder, 12 mm cell), top edge |
| J1 | 5V I2C Connector (back) | JST SH, 4 pin: pin 1 GND, 2 +5V, 3 I2C_DAT, 4 I2C_CLK |

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | (E-stop) | E-stop input, LOW = stop: bus E_STOP through R17 (1k), 100k pull-down R18 |
| D3 | INT | bus INT |
| D4 | SYNC | bus SYNC |
| D5 | LED | WS2812B status LED |
| D6 | CS | microSD chip select |
| D7 | alarm | alarm buzzer BZ1 (12 V, through Q1); the alarm light is D1, set by firmware |
| D8 | heat_sw | gas sensor 4 heater, 1.8 V or 5 V, through Q2 and relay K1 |
| D9 | CD | microSD card detect |
| D10 | SS | RTC (DS3234) chip select |
| D11 / D12 / D13 | DI / DO / CLK | SPI to the microSD card and the RTC |
| A0 | GS4 | gas sensor 4 (U5) |
| A1 | GS3 | gas sensor 3 (U4) |
| A2 / A3 | Soft_DAT / Soft_CLK | software I2C option for the BME280 and ENS160 (JP1/JP2) |
| A4 / A5 | I2C_DAT / I2C_CLK | bus I2C |
| A6 | GS1 | gas sensor 1 (U2) |
| A7 | GS2 | gas sensor 2 (U3) |

## Status

- Built: not yet built. The silkscreen title reads `SLC_IAQM`,
  `R2 11-2026`.
- Tested: no bench records yet.
- Known issues:
  [#9](https://github.com/feastorg/Slice_IAQM/issues/9) (core v1
  follow-ups: passives, buck values, input parts, I2C connector and silk
  title).

## Use

Firmware: none yet (`firmware/` holds a placeholder). A sketch must read
the e-stop (D2 on a Nano) with no internal pull-up, as
[Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input)
requires of a G3 board.

The alarm is the buzzer plus the status LED. D7 high sounds BZ1, and a
sketch shows the alarm on D1 (the WS2812B on D5), the light seen
through the case's status window. There is no separate alarm LED.

Solder jumpers on the back:

- **JP1 / JP2** put the BME280 and ENS160 on the bus I2C (1-2, bridged by
  default) or on the software I2C lines A2/A3 (2-3), for a stack where
  their addresses would conflict on the bus. A2 and A3 are
  digital-capable; A6 and A7 are analog inputs only on the Nano, so they
  carry gas sensors 1 and 2.
- **JP3** (open by default) ties the BME280's SDO to GND; open, PR1
  (4.7k to 3.3 V) holds it high. SDO sets the BME280's I2C address.
