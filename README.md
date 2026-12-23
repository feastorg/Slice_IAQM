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

## Gas sensors

| Ref | Type | Gas |
| --- | --- | --- |
| U2 | Winsen MQ-137 | ammonia |
| U3 | Winsen MQ-8 | hydrogen |
| U4 | Winsen MQ-136 | hydrogen sulfide |
| U5 | Winsen MQ-7 | carbon monoxide, with the switched heater |

U2-U4 are wired alike and take any MQ type with a 5 V heater, such as the
MQ-4 (methane) or MQ-2 (smoke). All four share one schematic symbol, so its
MPN field lists the four types. Each has a 4.7k load resistor (R6-R9).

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

- Built: not yet built. Read the known issues before ordering. The
  silkscreen title reads "BREAD Slice / Industrial Air / Quality Monitor /
  SLC_IAQM / G3 r1 12-2026".
- Assembly: snap the JLC panel's rails off and sand the edge before soldering the
  hand parts; a break-off tab sits partly in front of D1. Hold J1 while the
  rail snaps, since the other tab sits in front of its mounting pad next to
  pin 4.
- Soldered by hand, front: A1, BT1, BZ1, C5, C6, D1, D3, D4, J2, J3, K1, Q1,
  Q2, R17 and U2-U7. Back: IC1, U8 and U10. U6 and U7 have their pads
  underneath and need hot air.
- Tested: no bench records yet.
- Known issues:
  - **D3 is drawn backwards.** Its anode is on +12V and its cathode on the
    buzzer's switched side, so it shorts +12V to ground through Q1 when the
    alarm turns on. Solder it with the band toward the round pad (+12V), the
    opposite of the "K" on the silkscreen.
  - **+3V3 comes from the Nano's 3V3 pin, which cannot carry its load.** The
    ENS160 draws 29 mA on average and 79 mA at the start of a measurement, and
    the MQ-7's heater adds to that through the same 1.8 V regulator. Arduino
    rates that pin at 50 mA.
  - **The BME280 and ENS160 share the 5 V bus I2C with no level shifter.** Their
    lines are pulled up to 3.3 V, below the 3.5 V a 5 V Nano needs to be sure
    of a HIGH, and both chips are rated for 3.6 V at most: never on a bus pulled
    up to 5 V.
  - The ENS160's address pin is wired to its clock line, so its address (0x52
    or 0x53) depends on that line's level at power-up.
  - The BME280 and ENS160 sit about 3 mm from the gas sensors' heated bodies, so
    temperature reads high and humidity low.
  - [#9](https://github.com/feastorg/Slice_IAQM/issues/9): the buck's input
    parts, and a 3.3 V I2C connector behind a level translator.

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
