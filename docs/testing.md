---
title: "Testing"
description: "Test procedures and results."
---

# Testing

The board is not built, so nothing has been measured.

## The test sketch

It is in `firmware/`, for the steps with D2, D7, D8, the clock and the card. Load it from the repo's root:
`pio run -d firmware -t upload`, then `pio device monitor -d firmware`, 115200 baud. It has not run on a board.

- **It is no alarm.** A sensor that is missing, cold or broken reads near 0, as in clean air.
- Once a second it prints a line such as `D2=1 D7=0 D8=1 A6=120 A7=95 A1=88 A0=301 cycle=75s end=297 clock
  2000-01-02 00:03:12 OSF=0 card in`: the e-stop input, where 0 is stop, the buzzer, the MQ-7's heater,
  one raw reading of U2, U3, U4 and U5 in ADC counts, the seconds of the MQ-7's cycle, A0 at the end of
  the last 90 s, the clock, and whether a card is in.
- `b` sounds the buzzer for 3 s. `h` sets D8 HIGH. `c` starts the MQ-7's cycle, 60 s LOW and 90 s HIGH,
  again and again. `t` starts the clock at 2000-01-01 00:00:00 and clears OSF. `w` writes and reads the
  card and the clock in turn, and the line then ends with `rounds=12 errors card=0 clock=0`. `x` ends all
  of these, but the clock runs on.
- `clock NO ANSWER` or `card NO ANSWER`: that part does not answer. After a card that does not answer,
  send `w` again. The card needs FAT16 or FAT32, so up to 32 GB. A round is two blocks of the file
  `IAQMTEST.BIN`. A card that does not answer holds the sketch up for 2 s, so `x` comes late and the
  buzzer sounds longer. `w` goes on after a restart, until `x`.
- **D7 and D8 stay LOW while D2 is 0, and a stop sets them LOW and ends the cycle.** After its release
  only a new character switches one on. So the Loaf's e-stop must be released for these steps. A reset
  does the same, and opening the monitor usually resets the Nano.
- **D8 LOW does not switch the MQ-7's heater off: it gives it 5 V**, HIGH gives 1.44 V. So after a reset,
  `x` or a stop all four heaters are on at 5 V. Only switching the 12 V off turns them off. The sketch
  does not see the 12 V: if it goes while USB is in, `cycle=` counts on, but the sensors get cold, A6, A7
  and A1 fall to near 0, and the preheat starts again.
- D1 is blue for a second after a reset, then red while D2 is 0 and green while it is 1. Amber: `w` is on,
  but no card is in or it does not answer. On the desk, with the Nano alone, every input is open, so any
  values are right, also `clock NO ANSWER`.

## First power-up

1. Before any power, two checks. Both must pass: +5V could rise far above 5 V otherwise.
   - **Look** at U1's pin 1 under a magnifier, on the back, the pin nearest the `*`: the solder must
     wet both the pin and its pad, with no bridge to pin 2 or to the ground around it. A meter does not
     prove this joint: a probe on the pin can press it closed, and a reading at R28 does not include it.
   - **Measure** at the pad of R28 that faces R27, not at U1. To +5V (Nano pin 5V): about 4 ohm. About
     8 ohm means R27 or R29 is open, near 0 that one is shorted, and more than 9 ohm that both are open.
     To GND: well above 100 ohm once the capacitors have charged. Near 0 is a short.
2. Before you solder in the Nano and the gas sensors, and with the CR1220 fitted, + up: 12 V on J2, plus
   on pin 2 or 9, minus on pin 1, 5 or 10, current-limited to 0.2 A. Check the polarity twice: nothing
   protects the board from a reversed supply. +5V reads 5.00 to 5.15 V (with little load U1 runs up to 1 %
   high). Anything else: switch off at once and repeat step 1.
3. Switch off and solder in the Nano. Load the test sketch, with the Slice off the Loaf and the 12 V off:
   D1 turns red. With this Slice alone on the Loaf and nothing on its outputs: USB in, then switch the 12
   V on, with an oscilloscope on +5V. The peak stays under 5.5 V. This once: normally switch the Loaf on
   first. Above 5.5 V: switch off. Afterwards take USB out before you switch the Loaf off.

## Gas sensors

The limits are the makers': Winsen's manuals for the MQ-8 (version 1.3), MQ-136 and MQ-137
(version 1.4), and Hanwei's MQ-7 sheet of 2007.

1. Switch off and solder in the four sensors. Then 12 V on, D8 LOW, as after a reset or `x`: 4.90 to 5.10
   V between pins 2 and 5 of each, at the sensor's own pins. My calculation gives 4.91 to 5.09 V. Read the
   voltages in the first minute, so that a heater above 5.1 V is not left on, and again when the sensors
   are warm.
   - Above 5.10 V at a heater: switch off and bridge R27. That takes 0.047 V off +5V.
   - Still above: switch off and leave the 12 V off. The bridge has brought +5V down to U1's own voltage,
     so U1 is above its 5.05 V limit: replace it, remove the bridge and measure again.
     If a second U1 is also above, stop: the type runs high and the divider has to change.
   - Below 4.90 V: if the Nano's 5V is below 4.95 V, switch off and check R27 to R30 first: one shorted in
     the pair or one open in the series lowers +5V. Otherwise note +5V at the Nano and the voltage at the
     sensor, and do not use the readings of that sensor until the loss between them is found.
   - After any soldering at U1 or R27 to R30, repeat step 1 of the first power-up before you switch on. With
     the bridge on R27 the reading to +5V is near 0 ohm, and that is right.
2. `h` (D8 HIGH): 1.30 to 1.50 V between pins 2 and 5 of U5.
3. Before any calibration, preheat for 48 h or more: 72 h after one to six months of storage, 168 h
   after longer.
4. MQ-7: run the cycle of 60 s LOW and 90 s HIGH on D8 all that time: `c`, and leave USB and the monitor
   as they are. `end=` is A0 at the end of the 90 s. If it says `cycle=off`, a stop or a reset has ended
   the cycle and the heater has had 5 V since then: send `c` again.

## Clock

The limits are from the DS3234's data sheet, 19-5339 Rev 4.

1. 12 V on: set the time and clear OSF ([README](../README.md#clock)) with `t`, and write down when, by
   your watch. It counts seconds from 2000-01-01 00:00:00, and OSF stays 0.
2. Write and read the microSD card and the clock in turn, each in its own SPI mode: `w`, for a minute.
   `rounds` goes up, and no wrong byte in either: `errors card=0 clock=0`. Then `x`.
3. Oscilloscope on C13, USB out, 12 V off: from 2.70 to 2.45 V the voltage takes 0.3 ms or more. My
   calculation gives 0.5 ms or more.
4. 12 V and USB off for a day, then on: the time is right and OSF is 0. Right means that as much time has
   passed as on your watch since `t`.
5. Switch the 12 V off 20 times while the card is being written, USB out: the time stays right. Send `w`
   before you take USB out: the sketch goes on with it after each start, until `x`. Look at the time with
   USB in again, and send `x`. Use a card with nothing on it that you need: this can corrupt its files.
   After each start wait until D1 is green, and 2 s more: only then is the card being written. Amber means
   that it is not, and that cut does not count: put the card right, send `w` again with USB in, and go on.
   Leave the 12 V off for a few seconds each time. At the end `rounds` goes up again.

## Air sensors, buzzer and e-stop

1. JP1 and JP2 as built (1-2), read from the Loaf's controller: the BME280 answers at 0x77 and the ENS160
   at 0x52, both through U12, and their values are plausible. The ENS160 needs 1 hour at its very first
   start and 3 minutes after later ones (its sheet, 10.1 and 10.2). The test sketch does not read them: in
   this position the Nano is a target on that bus.
2. 12 V on, `b` (D7 HIGH): BZ1 is loud for 3 s. D7 LOW: it is silent.
3. D2 as a plain input: `D2=1` and green while the stack runs, `D2=0` and red while the e-stop is pressed,
   1 and green again after its release. Send `h` first: D8 goes to 0 with the stop and stays there.
