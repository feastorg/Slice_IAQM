// Slice_IAQM bench test sketch, for the steps of docs/testing.md. It is not the product
// firmware: no gas readings, no alarm, no I2C.
//
// NOT AN ALARM: a sensor that is missing, cold or broken reads near 0, as in clean air.
//
// Serial, 115200 baud, single characters:
//   b  the buzzer for 3 s
//   h  the MQ-7's heater at its low voltage (D8 HIGH)
//   c  the MQ-7's cycle: 60 s D8 LOW, 90 s D8 HIGH, again and again
//   t  the clock starts at 2000-01-01 00:00:00, and OSF is cleared
//   w  the card and the clock are written and read in turn, also after a restart
//   x  all of these off (the clock runs on), at any time
// One line per second:
//   D2=1 D7=0 D8=1 A6=120 A7=95 A1=88 A0=301 cycle=75s end=297 clock 2000-01-02 00:03:12
//   OSF=0 card in rounds=12 errors card=0 clock=0
#include <Arduino.h>
#include <SD.h>
#include <SPI.h>
#include <avr/eeprom.h>
#include <avr/wdt.h>
#include <bread_slice_core.h>
#include <bsc_status_led.h>

static const uint8_t ESTOP_PIN = 2;
static const uint8_t INT_PIN = 3;
static const uint8_t SYNC_PIN = 4;
static const uint8_t CARD_CS = 6;
static const uint8_t BUZZER = 7;   // HIGH: BZ1 on
static const uint8_t HEATER = 8;   // HIGH: K1 gives U5's heater 1.44 V, LOW: 5 V
static const uint8_t CARD_OUT = 9; // LOW: a card is in
static const uint8_t CLOCK_CS = 10;

static const unsigned long PRINT_MS = 1000;
static const unsigned long BUZZER_MS = 3000;
static const unsigned long CYCLE_LOW_MS = 60000, CYCLE_MS = 150000; // LOW first (README)
static const unsigned long RX_IDLE_MS = 100;
static const int LINE_MAX = 170;
static const uint16_t BLOCK = 512;
static const uint8_t CHUNK = 32;

static bsc::EStop estop(ESTOP_PIN, bsc::EStop::NoPullUp);
static bsc::StatusLed statusLed;
static volatile bool stopEdge = false; // D2 has changed since the last pass

static unsigned long buzzerAt = 0;
static bool cycle = false;
static unsigned long cycleAt = 0;
static int cycleEnd = -1; // A0 at the end of the last 90 s

// The step with 20 power cuts has USB out, so the card test goes on by itself after a
// restart. It drives no output.
static const uint8_t TEST_ON = 0xA5;
static uint8_t *const TEST_FLAG = (uint8_t *)0; // in the EEPROM
static bool cardTest = false;
static bool cardFailed = false;
static File file;
static uint8_t step = 0;
static uint32_t rounds = 0;
static uint16_t cardErrors = 0, clockErrors = 0;

// ---- The outputs

static void outputsOff()
{
    digitalWrite(BUZZER, LOW);
    digitalWrite(HEATER, LOW);
}

// A stop can be shorter than a pass, and nothing in the hardware switches these off.
static void onStopChange()
{
    stopEdge = true;
    outputsOff();
}

static void allOff()
{
    outputsOff();
    cycle = false;
}

// Not if a stop has come since the pass began. One that comes later is seen by
// onStopChange() as soon as interrupts are on again.
static void switchOn(uint8_t pin)
{
    noInterrupts();
    if (!stopEdge)
        digitalWrite(pin, HIGH);
    interrupts();
}

static void runOutputs(unsigned long now)
{
    if (digitalRead(BUZZER) == HIGH && now - buzzerAt >= BUZZER_MS)
        digitalWrite(BUZZER, LOW);
    if (!cycle)
        return;
    if (now - cycleAt >= CYCLE_MS)
    {
        cycleEnd = analogRead(A0);
        cycleAt += CYCLE_MS;
        digitalWrite(HEATER, LOW);
    }
    else if (now - cycleAt >= CYCLE_LOW_MS && digitalRead(HEATER) == LOW)
        switchOn(HEATER);
}

// ---- The clock, DS3234 (data sheet 19-5339): a register's address, with bit 7 set to
// write, then its bytes. 4 MHz is its limit.

static void clockSelect(uint8_t address)
{
    SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE1));
    digitalWrite(CLOCK_CS, LOW);
    SPI.transfer(address);
}

static void clockDeselect()
{
    digitalWrite(CLOCK_CS, HIGH);
    SPI.endTransaction();
}

static void writeClock(uint8_t address, uint8_t value)
{
    clockSelect(address);
    SPI.transfer(value);
    clockDeselect();
}

static void startClock()
{
    static const uint8_t START[7] = {0, 0, 0, 1, 1, 1, 0}; // s, min, h, weekday, day, month, year
    clockSelect(0x80);
    for (uint8_t v : START)
        SPI.transfer(v);
    clockDeselect();
    writeClock(0x8F, 0); // OSF, and the 32 kHz output off
}

static void printTwo(uint8_t bcd, char before)
{
    Serial.print(before);
    Serial.print(char('0' + (bcd >> 4)));
    Serial.print(char('0' + (bcd & 0x0F)));
}

static void printClock()
{
    uint8_t r[16];
    clockSelect(0x00);
    for (uint8_t &v : r)
        v = SPI.transfer(0);
    clockDeselect();
    Serial.print(F(" clock "));
    // An open or a stuck line gives all 0 or all 1, and neither has a valid day.
    if (r[4] == 0 || r[4] > 0x31)
    {
        Serial.print(F("NO ANSWER"));
        return;
    }
    Serial.print(F("20"));
    Serial.print(char('0' + (r[6] >> 4)));
    Serial.print(char('0' + (r[6] & 0x0F)));
    printTwo(r[5] & 0x7F, '-');
    printTwo(r[4], '-');
    printTwo(r[2], ' ');
    printTwo(r[1], ':');
    printTwo(r[0], ':');
    Serial.print(F(" OSF="));
    Serial.print(r[15] >> 7);
}

// ---- The card and the clock in turn. Two blocks of a file, so that a block is read from the
// card and not from the library's buffer.

static uint8_t pattern(uint8_t block, uint16_t i)
{
    return rounds * 31 + block * 101 + i + (i >> 5);
}

static void testClockMemory()
{
    writeClock(0x98, 0); // the SRAM's address; it counts up by itself
    clockSelect(0x99);
    for (uint8_t i = 0; i < CHUNK; i++)
        SPI.transfer(pattern(step, i));
    clockDeselect();
    writeClock(0x98, 0);
    clockSelect(0x19);
    bool good = true;
    for (uint8_t i = 0; i < CHUNK; i++)
        good &= SPI.transfer(0) == pattern(step, i);
    clockDeselect();
    if (!good && clockErrors < UINT16_MAX)
        clockErrors++;
}

// False if the card does not do it. A wrong byte is only counted.
static bool writeBlock(uint8_t block)
{
    uint8_t data[CHUNK];
    for (uint16_t i = 0; i < BLOCK; i += CHUNK)
    {
        for (uint8_t k = 0; k < CHUNK; k++)
            data[k] = pattern(block, i + k);
        if (file.write(data, CHUNK) != CHUNK)
            return false;
    }
    return true;
}

static bool readBlock(uint8_t block)
{
    uint8_t data[CHUNK];
    bool good = true;
    for (uint16_t i = 0; i < BLOCK; i += CHUNK)
    {
        if (file.read(data, CHUNK) != CHUNK)
            return false;
        for (uint8_t k = 0; k < CHUNK; k++)
            good &= data[k] == pattern(block, i + k);
    }
    if (!good && cardErrors < UINT16_MAX)
        cardErrors++;
    return true;
}

static void stopCard(bool failed)
{
    file.close();
    cardFailed = failed;
    step = 0;
}

static void setCardTest(bool on)
{
    cardTest = on;
    eeprom_update_byte(TEST_FLAG, on ? TEST_ON : 0xFF);
    stopCard(false);
    if (on)
        rounds = cardErrors = clockErrors = 0;
}

// One step a pass: a block of the card, and the clock's memory before it.
static void runCardTest()
{
    if (digitalRead(CARD_OUT) == HIGH)
    {
        if (file || cardFailed)
            stopCard(false);
        return;
    }
    if (cardFailed)
        return;
    if (!file)
    {
        if (SD.begin(CARD_CS))
            file = SD.open("IAQMTEST.BIN", O_READ | O_WRITE | O_CREAT);
        if (!file)
            stopCard(true);
        return;
    }
    testClockMemory();
    bool done;
    switch (step)
    {
    case 0:
        done = file.seek(0) && writeBlock(0);
        break;
    case 1:
        done = writeBlock(1);
        file.flush();
        break;
    case 2:
        done = file.seek(0) && readBlock(0);
        break;
    default:
        done = readBlock(1);
        if (done)
            rounds++;
    }
    if (!done)
    {
        if (cardErrors < UINT16_MAX)
            cardErrors++;
        stopCard(true);
        return;
    }
    step = (step + 1) % 4;
}

// ---- The console

static void printPin(const __FlashStringHelper *name, int value)
{
    Serial.print(name);
    Serial.print(value);
}

static void printState(unsigned long now)
{
    printPin(F("D2="), digitalRead(ESTOP_PIN));
    printPin(F(" D7="), digitalRead(BUZZER));
    printPin(F(" D8="), digitalRead(HEATER));
    printPin(F(" A6="), analogRead(A6));
    printPin(F(" A7="), analogRead(A7));
    printPin(F(" A1="), analogRead(A1));
    printPin(F(" A0="), analogRead(A0));
    Serial.print(F(" cycle="));
    if (cycle)
    {
        Serial.print((now - cycleAt) / 1000);
        Serial.print('s');
    }
    else
        Serial.print(F("off"));
    Serial.print(F(" end="));
    if (cycleEnd < 0)
        Serial.print('-');
    else
        Serial.print(cycleEnd);
    printClock();
    Serial.print(F(" card "));
    if (digitalRead(CARD_OUT) == HIGH)
        Serial.print(F("out"));
    else
        Serial.print(cardFailed ? F("NO ANSWER") : F("in"));
    if (cardTest)
    {
        Serial.print(F(" rounds="));
        Serial.print(rounds);
        printPin(F(" errors card="), cardErrors);
        printPin(F(" clock="), clockErrors);
    }
    Serial.println();
}

static void command(char c, unsigned long now)
{
    switch (c)
    {
    case 'b':
        buzzerAt = now;
        switchOn(BUZZER);
        break;
    case 'h':
        cycle = false;
        switchOn(HEATER);
        break;
    case 'c':
        cycle = true;
        cycleAt = now;
        cycleEnd = -1;
        digitalWrite(HEATER, LOW);
        break;
    case 't':
        startClock();
        break;
    case 'w':
        setCardTest(true);
        break;
    case 'x':
        allOff();
        setCardTest(false);
        break;
    }
}

static void outputAt(uint8_t pin, uint8_t level)
{
    digitalWrite(pin, level);
    pinMode(pin, OUTPUT);
}

void setup()
{
    // The flag of a watchdog reset keeps the watchdog on, at 16 ms, whatever
    // wdt_disable() does. Without a bootloader nothing else clears it.
    MCUSR = 0;
    wdt_disable();
    outputAt(BUZZER, LOW);
    outputAt(HEATER, LOW);
    outputAt(CARD_CS, HIGH);
    outputAt(CLOCK_CS, HIGH);
    pinMode(CARD_OUT, INPUT); // R14 pulls it up
    // Both go straight to the slot bus, which other Slices share.
    pinMode(INT_PIN, INPUT);
    pinMode(SYNC_PIN, INPUT);
    estop.begin();
    statusLed.begin();
    statusLed.set(bsc::StatusLed::Boot);
    SPI.begin();
    Serial.begin(115200);
    // Nothing is on yet. It is also longer than the 0.3 s that the clock needs.
    bsc::bootWait(estop, 1000, nullptr);
    cardTest = eeprom_read_byte(TEST_FLAG) == TEST_ON;
    attachInterrupt(digitalPinToInterrupt(ESTOP_PIN), onStopChange, CHANGE);
    // The SD library waits up to 2 s for a card that does not answer. The interrupt switches
    // the outputs off also in that time.
    wdt_enable(WDTO_4S);
}

void loop()
{
    wdt_reset();
    const unsigned long now = millis();

    noInterrupts();
    const bool edge = stopEdge;
    stopEdge = false;
    interrupts();
    estop.update(edge || digitalRead(ESTOP_PIN) == LOW, now);
    const bool held = estop.asserted();
    if (held)
        allOff();
    // Amber: the card test is wanted, but it does not run. With USB out only D1 shows that.
    statusLed.set(bsc::StatusLed::stateFor(held, cardTest && !file));

    static unsigned long lastPrint = 0, lastRx = 0;
    static bool wasHeld = true; // so that nothing sent before the start counts
    static bool flood = false;
    int n = Serial.available();
    // A full buffer may have lost an x.
    if (n >= SERIAL_RX_BUFFER_SIZE - 1)
    {
        allOff();
        flood = true;
    }
    if (n)
        lastRx = now;
    else if (now - lastRx >= RX_IDLE_MS)
        flood = false;
    // What came before the end of a stop or of a flood switches nothing on, whether it has
    // been read or not. Only an x counts.
    if (held || wasHeld || flood)
    {
        while (n--)
            if (Serial.read() == 'x')
                command('x', now);
    }
    else if (n)
        command(Serial.read(), now); // one a pass
    wasHeld = held;

    runOutputs(now);
    if (cardTest)
        runCardTest();

    // Only if the line fits into the transmit buffer: printing never waits.
    if (now - lastPrint >= PRINT_MS && Serial.availableForWrite() >= LINE_MAX)
    {
        lastPrint = now;
        printState(now);
    }
}
