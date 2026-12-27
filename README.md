# Industrial Air Quality Monitor (IAQM)

IAQM monitors air quality and raises an alarm. It carries four MQ-series
analog gas sensors (U2-U5; the fourth, U5, is an MQ-7 with a heater
switched between 1.44 V and 5 V), a Bosch BME280 for temperature,
humidity and pressure, a ScioSense ENS160 for TVOC, eCO2 and AQI, a
DS3234 real-time clock with a coin cell, a level-shifted microSD card
for logging, and an alarm buzzer. The sensor choices are listed in
[`hardware/README.md`](hardware/README.md).

**It is not a safety device.** A sensor that is missing, cold or broken reads
near 0 V, the same as clean air. Never rely on it to warn people of carbon
monoxide, hydrogen sulfide or any other gas.

**Board:** S, 70 × 100 mm · **MCU:** Arduino Nano ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_IAQM/)

## Connections

The bus socket on this board is J2. The gas sensors are board-mounted
parts, not connectors.

| Ref | Label on the board | What it carries |
| --- | --- | --- |
| J3 | (none) | microSD card slot, top edge, through the TXB0104 level shifter (U8) |
| BT1 | CELL + UP | coin cell for the RTC (Keystone 3000 holder): CR1220, 3 V, never a rechargeable one, top edge, + side up |
| J1 | 5V I2C not Qwiic (back) | JST SH, 4 pin: pin 1 GND, 2 +5V, 3 I2C_DAT, 4 I2C_CLK |

## Gas sensors

| Ref and label | Type | Gas |
| --- | --- | --- |
| U2 MQ-137 NH3 | Winsen MQ-137 | ammonia |
| U3 MQ-8 H2 | Winsen MQ-8 | hydrogen |
| U4 MQ-136 H2S | Winsen MQ-136 | hydrogen sulfide |
| U5 MQ-7 CO | Winsen MQ-7 | carbon monoxide, with the switched heater |

U2-U4 are wired alike and take any MQ type with a 5 V heater and pins on a
9.5 mm circle, such as the MQ-4 (methane) or MQ-2 (smoke). An MQ-7 fits U5 only
if its pins are on the 9.5 mm circle: Hanwei's sheet also shows a body with a
17 mm one.

What the makers' sheets ask for, and what the board gives:

| | U2 MQ-137, U3 MQ-8, U4 MQ-136 | U5 MQ-7 | On this board |
| --- | --- | --- | --- |
| Heater, high | 5.0 ± 0.1 V | 5 ± 0.1 V, 60 s | 4.93 to 5.09 V, U5 4.91 to 5.09 V |
| Heater, low | none | 1.4 ± 0.1 V, 90 s | 1.38 to 1.49 V |
| Heater resistance, cold | 29 ± 3 ohm | 33 ohm ± 5 % | 0.75 A at most for all four |
| Load resistor in the test | 4.7k | 10k (5k to 47k) | R6-R8 4.7k, R9 10k |
| Preheat before use | over 48 h | 48 h or more | |

- **Editions I read:** Winsen's manuals for the MQ-8 (version 1.3), MQ-136 and
  MQ-137 (version 1.4), and Hanwei's MQ-7 sheet of 2007. I found no Winsen sheet
  for the MQ-7. The files are named in the
  [manifest](https://github.com/CameronBrooks11/mq-gas-sensor/blob/main/datasheets/manifest.toml)
  of my mq-gas-sensor library.
- **The voltages are calculated,** from the parts' limits and the board's copper
  at 60 °C. Nothing has been measured. U5's 4.91 V holds for full 35 µm copper: with 20 %
  less copper and 0.2 A of other load it is 4.90 V.
- **The upper limit rests on one table.** The AP63205's sheet gives 4.95 to 5.05 V in
  continuous conduction, but no load curve for this type, and the curves of its sister
  AP63200 sit about 3 % high. So measure each heater when you first switch them on
  ([testing](docs/testing.md#gas-sensors)).
- **Never give a heater more than 5.1 V.** Winsen warns of a damaged heater and a
  changed sensitivity.
- **After storage** Winsen asks for more preheat: 48 h after less than a month,
  72 h up to six months and 168 h beyond.
- **Hanwei parts:** its older sheets suggest higher load resistors: about 10k for
  the MQ-8, 20k for the MQ-136 and 47k for the MQ-137. Change R6-R8 to match if you
  fit Hanwei parts and use its curves.
- **Pins:** 1.0 mm on a 9.5 mm circle, heater on 2 and 5, 1 joined to 3 and 4 to 6.
  Winsen's MQ-8 manual gives no circle: the 9.5 mm are from its MQ-136 and MQ-137
  manuals and from Hanwei's MQ-7 and MQ-8 (2009) sheets. The footprint agrees.
  Solder by hand, 250 °C and under 3 s a pin (Winsen).

**Heater supply.** The four heaters take at most 0.75 A, about 0.35 A from the
Loaf's 12 V. R27 to R30 make U1 hold +5V at 5.05 V (5.00 to 5.10 V), because up
to 0.08 V is lost on the way: 0.03 V in Q3 and Q5, 0.04 V in the copper and, for
U5, 0.02 V in relay K1.

R27 and R29 stand in parallel and R28 and R30 in series, so that no single one of
them can let +5V run away:

| Fault | +5V |
| --- | --- |
| none | 5.00 to 5.10 V |
| R27 or R29 open, or R28 or R30 shorted | 5.04 to 5.15 V |
| R27 or R29 shorted, or R28 or R30 open | 4.95 to 5.05 V |

With little load add up to 0.05 V. At 5.20 V every part on +5V is still inside its
limits: the LED D1 has the lowest, 5.3 V, and the DS3234 takes 5.5 V. In the second
row the heaters may see up to 5.14 V, just above what their sheets allow, and in the
third 4.87 V at worst.

**Not covered:** an open joint at U1's pin 1, or a solder bridge from that pin's net
to GND. +5V can then rise far above 5 V. Check both before the first power-up
([testing](docs/testing.md#first-power-up)).

The Nano measures against its own 5 V, and the sensors run from nearly the same
voltage, so a reading does not move with it: the sensors' supply is less than 1 %
below the Nano's. For readings in volts, take the Nano's 5 V as 5.02 V.

Q3 and Q5 connect the heaters (+5VH) only while the 12 V is up: Q4 turns them on
at 6 to 8.5 V. **On USB alone the gas sensors are off**, except the MQ-7's low phase,
about 44 mA, if the sketch sets D8 HIGH. So the Nano's USB supply is not overloaded;
the BME280, the ENS160, the clock and the card still work. **The buzzer is faint or
silent on USB alone:** it needs 8 to 16 V, and only about 4 V reaches it. A sketch
cannot switch the heaters and has no input that tells it they are off.

**MQ-7 heater.** Relay K1 chooses the voltage. With D8 LOW, and at reset, the
heater gets 5 V; with D8 HIGH it gets the low phase from the 1.8 V rail through
R20 (8.2 ohm): 1.44 V on a 33 ohm heater, 1.38 to 1.49 V over all tolerances.
A sketch must run the cycle: **60 s LOW, then 90 s HIGH**, each within 1 s, and read A0 at
the end of the 90 s. In other types R20 = R_heater x (1.8 / V_low - 1), 0805. A shorted
heater puts 0.4 W into R20, which is a 0.125 W part: replace R20 after such a
fault.

## Clock

The numbers are from the DS3234's data sheet, 19-5339 Rev 4 (3/15).

- **Cell:** a 3 V lithium CR1220. The DS3234 takes 2.0 to 3.8 V there, so never fit a
  rechargeable cell. It draws 2.3 µA at most, averaged. A new cell does not start the
  clock: it starts when the board first gets its 5 V.
- **Fit the cell before you use the clock:** without it VBAT is open, which the sheet does
  not allow.
- **SPI:** mode 1 or 3, 4 MHz at most. The microSD card needs mode 0, so a sketch sets the
  mode for each of them (`SPI.beginTransaction`).
- **After power-up** the clock takes up to 0.3 s before it answers.
- **At the first start** set the time and write 0x00 to register 8Fh. That clears OSF, the
  flag for a stopped clock, and turns off the unused 32 kHz output, which otherwise also runs
  from the cell. Read OSF (0Fh, bit 7) at every start: 1 means the time is not valid.
- **With the 12 V and USB off** it keeps time from the cell, and SPI is blocked.
- **R15, C21 and C22** slow the fall of the clock's supply at switch-off to 0.5 ms or more
  (calculated). The sheet asks for 0.3 ms at least. R31 keeps the clock deselected until a
  sketch drives D10. The cost: for about the last 0.5 ms at switch-off the Nano's HIGH on
  SS is below the clock's guaranteed high level, 0.7 x its supply. I do not expect this to
  matter, and a [test](docs/testing.md#clock) covers it.
- **Footprint:** IC1's names the sheet's drawing and package code (210042-W20-H2). Its pad
  rows are 9.42 mm apart, against 9.46 mm in LCSC's footprint for this part, with the same
  pitch. I have not seen Maxim's drawing itself.
- **Soldering:** two reflow passes at most, 260 °C, and no ultrasonic cleaning, which can
  damage its crystal.

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | (E-stop) | E-stop input, LOW = stop, through the buffer U13 |
| D3 | INT | bus INT |
| D4 | SYNC | bus SYNC |
| D5 | LED | WS2812B status LED |
| D6 | CS | microSD chip select |
| D7 | alarm | alarm buzzer BZ1 (12 V, through Q1); the alarm light is D1, set by firmware |
| D8 | heat_sw | gas sensor 4 heater through Q2 and relay K1: LOW = 5 V, HIGH = 1.44 V |
| D9 | CD | microSD card detect, LOW = card in |
| D10 | SS | RTC (DS3234) chip select |
| D11 / D12 / D13 | DI / DO / CLK | SPI to the microSD card and the RTC |
| A0 | GS4 | gas sensor 4 (U5) |
| A1 | GS3 | gas sensor 3 (U4) |
| A2 / A3 | Soft_DAT / Soft_CLK | software I2C option for the BME280 and ENS160 (JP1/JP2) |
| A4 / A5 | I2C_DAT / I2C_CLK | bus I2C |
| A6 | GS1 | gas sensor 1 (U2) |
| A7 | GS2 | gas sensor 2 (U3) |

## Status

- Built: not yet built. The silkscreen title reads "BREAD Slice / Industrial Air / Quality Monitor /
  SLC_IAQM / G3 r1 12-2026".
- Assembly: snap the JLC panel's rails off and sand the edge before soldering the
  hand parts; a break-off tab sits partly in front of D1. Hold J1 while the
  rail snaps, since the other tab sits in front of its mounting pad next to
  pin 4.
- Soldered by hand, front: A1, BT1, BZ1, C5, C6, D1, D3, D4, J2, J3, K1, Q1,
  Q2 and U2-U7. JLC places every part on the back. U6 and U7 have their
  pads underneath and need hot air.
- **Solder BZ1 first, then D3 clear of it:** their bodies are only 0.2 mm apart.
- **No screws through Q1 and Q2:** solder them only. Their metal tabs carry the
  switched side of the buzzer and of relay K1, and on the back the ground copper
  starts 2.25 mm from the hole's centre, under a screw's head; at Q2 the SPI track DO is
  almost as close. If a screw joins them, Q1
  sounds the buzzer all the time. Q2 holds K1 on, so U5's heater stays at 1.44 V and the
  CO reading is wrong with no error.
- Tested: no bench records yet. The first board must still show ([testing](docs/testing.md)):
  - +5V below 5.5 V when the 12 V comes on, and 4.90 to 5.10 V at every heater
  - U5's low phase at 1.30 to 1.50 V
  - the clock: SPI together with the card, the fall of its supply, and time kept from the cell
  - the BME280 and the ENS160 through U12, the buzzer on 12 V and the e-stop input
- Known issues:
  - U2-U5's holes are 1.2 mm for 1.0 mm pins. At JLC's tolerance they are at least 1.12 mm.
  - Q1's and Q2's lead holes are 1.3 mm: Infineon allows a lead of 1.01 x 0.61 mm, which
    is 1.18 mm across its corners.
  - The BME280 and ENS160 sit beside the bus socket, about 40 mm from the gas
    sensors and 30 mm from the buck. The heaters' 3 to 4 W still warm the
    case, so temperature reads somewhat high and humidity low.
  - [#9](https://github.com/feastorg/Slice_IAQM/issues/9): the buck's input
    parts, and a 3.3 V I2C connector behind a level translator.

## Use

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at
most), so it stays off while only USB feeds the Slice. USB still puts about 4 V on the bus of an
unpowered Loaf: do not plug USB into a Slice there. Unplug it before you switch the Loaf off: other
Slices may lack this protection.

Firmware: `firmware/` holds a test sketch for the bench. It prints the raw sensor readings, the clock and the
e-stop input, runs the MQ-7's heater cycle and the buzzer, and tests the card and the clock together;
[Testing](docs/testing.md) uses it. It gives no gas readings and no alarm, it does not read the BME280 and the
ENS160, and it has not run on hardware.

**D2 is the stack's e-stop.** Never make it an output and never switch its pull-up on: U13 keeps
such a sketch from holding the other Slices at run, but this Slice would no longer see a stop.
Do not run example sketches that use pins 2 to 5: D3, D4 and D5 are INT, SYNC and the status LED.
([Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input))

The alarm is the buzzer plus the status LED. D7 high sounds BZ1, and a
sketch shows the alarm on D1 (the WS2812B on D5), the light seen
through the case's status window. There is no separate alarm LED.

Solder jumpers on the back:

- **JP1 / JP2** put the BME280 and ENS160 on the bus I2C (1-2, bridged by
  default) or on the software I2C lines A2/A3 (2-3), for a stack where
  their addresses would conflict on the bus. Set both to 2-3 when this
  Nano reads the sensors: in 1-2 they answer the Loaf's controller, and the
  Nano is a target on the same bus. A2 and A3 are
  digital-capable; A6 and A7 are analog inputs only on the Nano, so they
  carry gas sensors 1 and 2.
- **JP3** (open by default) ties the BME280's SDO to GND; open, PR1
  (4.7k to 3.3 V) holds it high. SDO sets the BME280's I2C address: 0x77 as built, 0x76
  with JP3 closed.

U12 (PCA9306) shifts the sensors' I2C between 5 V and 3.3 V. It sits after
JP1 and JP2, so both I2C choices pass through it. The board has no pull-ups on
the 5 V side: the bus controller supplies them, and a sketch that uses A2/A3
turns on the Nano's internal pull-ups there.

The ENS160's address is fixed at 0x52: its ADDR pin is on GND.
