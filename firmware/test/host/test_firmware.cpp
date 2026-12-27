// The firmware on a model of the outputs, the clock (DS3234, data sheet 19-5339) and a card.
#include <Arduino.h>
#include <algorithm>
#include "check.h"
#include "../../src/main.cpp"

enum { STOP = 2, BZ = 7, HEAT = 8, CD = 9, SS = 10 };

// ---- The clock. It counts from `setAt` on, or stands if it was never set.
static uint8_t reg[0x1A], sram[256];
static bool clockThere = true, badSpi;
static unsigned long setAt;
static int spiByte; // of this transaction, 0 is the address
static uint8_t pointer;
static int ramFlips; // so many of the next reads of the SRAM give a wrong byte
static uint8_t bcd(int v) { return v / 10 << 4 | v % 10; }
static void copyTime()
{
    unsigned long s = (hostMs - setAt) / 1000;
    reg[0] = bcd(s % 60);
    reg[1] = bcd(s / 60 % 60);
    reg[2] = bcd(s / 3600 % 24);
    reg[4] = bcd(1 + s / 86400);
}
static uint8_t spi(uint8_t out)
{
    badSpi |= hostLevel[SS] != LOW || !SPI.open || !SPI.begun || SPI.now.mode != SPI_MODE1 || SPI.now.hz > 4000000 ||
              SPI.now.order != MSBFIRST;
    if (!clockThere)
        return 0xFF;
    if (spiByte++ == 0)
    {
        pointer = out;
        if (!(out & 0x80) && !(reg[0xF] & 0x80))
            copyTime();
        return 0xFF;
    }
    const uint8_t a = pointer & 0x7F;
    uint8_t in = 0xFF;
    if (a == 0x19)
    {
        if (pointer & 0x80)
            sram[reg[0x18]] = out;
        else
            in = sram[reg[0x18]] ^ (ramFlips && ramFlips-- ? 4 : 0);
        reg[0x18]++;
        return in;
    }
    if (pointer & 0x80)
    {
        badSpi |= a > 6 && a != 0xF && a != 0x18;
        reg[a] = out;
        if (a == 0)
            setAt = hostMs;
    }
    else
        in = reg[a];
    pointer++;
    return in;
}

// ---- The outputs.
static bool cameOn; // the buzzer or D8 came on
static bool startSafe = true;
static void onPin(uint8_t pin, int level)
{
    cameOn |= (pin == BZ || pin == HEAT) && level == HIGH && hostWritten[pin] == LOW;
    if (pin == SS && level == LOW && hostWritten[pin] == HIGH)
        spiByte = 0;
}
static void onMode(uint8_t pin, int mode)
{
    if (mode == OUTPUT)
        startSafe &= hostWritten[pin] == (pin == BZ || pin == HEAT ? LOW : HIGH);
}
static int analog[22];

static bool led(int r, int g, int b)
{
    const uint8_t *f = bsc_host_led_frame; // green, red, blue
    return f[0] == g && f[1] == r && f[2] == b;
}
static std::string run(long ms)
{
    Serial.out.clear();
    for (const unsigned long end = hostMs + ms; (long)(end - hostMs) > 0;)
    {
        hostMs++;
        loop();
    }
    return Serial.out;
}
static std::string send(const char *s, long ms = 100)
{
    Serial.in += s;
    return run(ms);
}
static bool has(const std::string &s, const char *what)
{
    if (s.find(what) != std::string::npos)
        return true;
    printf("no [%s] in [%s]\n", what, s.substr(0, 600).c_str());
    return false;
}
static int lines(const std::string &s)
{
    int n = 0;
    for (char c : s)
        n += c == '\n';
    return n;
}
static void press() { hostLevel[STOP] = LOW; hostEdge(); }
static void release() { hostLevel[STOP] = HIGH; hostEdge(); }
static bool off() { return hostLevel[BZ] == LOW && hostLevel[HEAT] == LOW; }
// How long D8 stays at this level, up to 200 s.
static long stays(int level)
{
    const unsigned long from = hostMs;
    while (hostLevel[HEAT] == level && hostMs - from < 200000)
        run(1);
    return hostMs - from;
}

int main()
{
    hostSpi = spi;
    hostBeforePin = onPin;
    hostOnMode = onMode;
    hostAnalog = [](uint8_t pin) { return analog[pin]; };
    analog[A6] = 120, analog[A7] = 95, analog[A1] = 88, analog[A0] = 301;
    hostLevel[CD] = HIGH; // no card
    reg[4] = reg[5] = 1, reg[0xF] = 0x88; // a new clock

    // Power-up with a stop in the first half of the boot wait. What was sent before the
    // start does not count.
    hostWritten[BZ] = hostWritten[HEAT] = HIGH;
    Serial.in = "bhctw";
    static bool blue = true; // all through the boot wait
    hostOnRead = [] {
        blue = blue && led(0, 0, 50);
        hostLevel[STOP] = hostMs > 500;
    };
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
    hostOnRead = nullptr;
    CHECK(blue && led(0, 0, 50));
    CHECK(startSafe && off());
    CHECK(Serial.baud == 115200);
    CHECK(estop.count() == 1 && !estop.asserted()); // the boot wait sampled the line
    CHECK(hostWdtWentOff && hostWdtOffFirst);
    CHECK(hostWdtOn && hostWdtTimeout == WDTO_4S && hostWdtOnMs >= 1000);
    CHECK(hostIsrPin == STOP && hostIsrMode == CHANGE);
    for (int p = 0; p < 22; p++)
    {
        const bool out = p == 6 || p == BZ || p == HEAT || p == SS;
        CHECK(hostMode[p] == (out ? OUTPUT : (p >= 2 && p <= 4) || p == CD ? INPUT : -1));
    }
    CHECK(hostLevel[6] == HIGH && hostLevel[SS] == HIGH);

    // The line, once a second.
    cameOn = false;
    hostWdtResets = 0;
    CHECK(run(1000) == "D2=1 D7=0 D8=0 A6=120 A7=95 A1=88 A0=301 cycle=off end=- clock 2000-01-01 00:00:00 OSF=1 card out\r\n");
    CHECK(hostWdtResets == 1000);
    CHECK(lines(run(5000)) == 5);
    CHECK(!cameOn && !cardTest && hostEepromWrites == 0 && hostCardBegins == 0);
    CHECK(led(0, 25, 0));

    // The clock: it starts at t, and OSF goes. Nothing but t sets it.
    CHECK(has(send("t", 1100), " clock 2000-01-01 00:00:0"));
    CHECK(reg[0xF] == 0 && reg[5] == 1 && reg[6] == 0 && reg[3] >= 1 && reg[3] <= 7);
    CHECK(has(run(7000), " clock 2000-01-01 00:00:07 OSF=0 card out\r\n"));
    hostMs += 86400000UL;
    std::string s = run(1000);
    CHECK(has(s, " clock 2000-01-02 00:00:0"));
    send("t");
    hostMs += 26UL * 86400000 + 45296000; // the 27th, 12:34:56
    CHECK(has(run(3000), " clock 2000-01-27 12:34:58 OSF=0"));
    reg[0xF] = 0x80; // it had stopped
    CHECK(has(run(1000), " OSF=1 card out"));
    // A clock that does not answer gives no time, whether its line is HIGH or LOW.
    clockThere = false;
    CHECK(has(run(1000), " clock NO ANSWER card out\r\n"));
    clockThere = true;
    for (int i = 0; i < 16; i++)
        reg[i] = 0;
    reg[0xF] = 0x80;
    CHECK(has(run(1000), " clock NO ANSWER card out\r\n"));
    reg[4] = reg[5] = 1;
    send("t");
    CHECK(!badSpi);

    // The buzzer: 3 s, then off by itself, and x at once.
    send("b", 5);
    CHECK(hostLevel[BZ] == HIGH && hostLevel[HEAT] == LOW);
    run(2900);
    CHECK(hostLevel[BZ] == HIGH);
    run(200);
    CHECK(hostLevel[BZ] == LOW);
    send("b", 5);
    send("x", 5);
    CHECK(off());
    // The heater's low voltage, for as long as it takes.
    send("h", 5);
    CHECK(hostLevel[HEAT] == HIGH && hostLevel[BZ] == LOW);
    CHECK(has(run(200000), "D2=1 D7=0 D8=1 A6="));
    CHECK(hostLevel[HEAT] == HIGH);
    send("x", 5);
    CHECK(off());

    // The cycle: 60 s LOW, 90 s HIGH, and A0 at the end of the 90 s.
    send("c", 1);
    CHECK(labs(stays(LOW) - 60000) < 100);
    analog[A0] = 297;
    CHECK(labs(stays(HIGH) - 90000) < 100);
    analog[A0] = 301;
    CHECK(has(run(75000), "D8=1 A6=120 A7=95 A1=88 A0=301 cycle=74s end=297 "));
    CHECK(has(run(1000), " cycle=75s end=297 "));
    run(1000);
    for (int i = 0; i < 1000; i++) // 42 h later the times are the same
    {
        const long high = stays(HIGH), low = stays(LOW);
        if (i && (labs(high - 90000) > 100 || labs(low - 60000) > 100))
            CHECK(!"the cycle drifts");
    }
    // c starts again, h and x end it.
    send("c", 10);
    CHECK(hostLevel[HEAT] == LOW);
    CHECK(has(run(1000), " end=- "));
    run(70000);
    CHECK(hostLevel[HEAT] == HIGH);
    send("x", 10);
    cameOn = false;
    CHECK(has(run(300000), " cycle=off end=- "));
    CHECK(!cameOn && off());
    send("ch", 200000);
    CHECK(hostLevel[HEAT] == HIGH);
    send("x");

    // A stop: both off at once, by the interrupt. Nothing comes back, the cycle neither.
    send("bh", 10);
    CHECK(hostLevel[BZ] == HIGH && hostLevel[HEAT] == HIGH);
    press();
    CHECK(off());
    loop();
    CHECK(led(50, 0, 0));
    cameOn = false;
    send("bhc");
    CHECK(has(run(1000), "D2=0 D7=0 D8=0 "));
    CHECK(led(50, 0, 0)); // for as long as it lasts
    send("bhc");
    release();
    run(300000);
    CHECK(!cameOn && led(0, 25, 0));
    send("c", 1000);
    press();
    release();
    CHECK(has(run(300000), " cycle=off end=- "));
    CHECK(!cameOn);
    int kept = 0, tried = 0;
    for (const char *before : {"", "b", "h", "c", "bhbh"})
        for (int ms = 0; ms < 40; ms++, tried++)
        {
            send("bh");
            kept += hostLevel[BZ] == LOW || hostLevel[HEAT] == LOW;
            cameOn = false;
            press();
            run(ms);
            Serial.in += before;
            release();
            run(100);
            kept += !off() || cameOn;
        }
    // What comes in the time before the LED is green again does not count either.
    for (int ms = 0; ms < 40; ms++, tried++)
    {
        send("x");
        press();
        run(5);
        release();
        run(ms);
        const bool green = led(0, 25, 0);
        cameOn = false;
        send("h");
        kept += cameOn != green;
    }
    printf("%d stops\n", tried);
    CHECK(kept == 0);
    // A stop between the look at the flag and the switch, and one inside switchOn().
    send("x");
    static bool once;
    once = true;
    Serial.in = "h";
    Serial.onAvailable = [] {
        if (once)
            press(), release();
        once = false;
    };
    cameOn = false;
    run(100);
    Serial.onAvailable = nullptr;
    CHECK(!cameOn && off());
    once = true;
    hostBeforePin = [](uint8_t pin, int level) {
        onPin(pin, level);
        if (once && pin == HEAT && level == HIGH)
        {
            once = false;
            press(), release();
        }
    };
    Serial.in = "h";
    loop();
    hostBeforePin = onPin;
    CHECK(!once && off());
    run(100);
    // A full receive buffer may have lost an x.
    send("bh");
    Serial.in = std::string(63, 'h');
    run(150);
    CHECK(off());
    send("\r\n01BHCTWX", 300);
    CHECK(off() && !cardTest);

    // The card and the clock in turn: every byte written and read, both blocks, no error.
    CHECK(has(send("w", 1100), " card out rounds=0 errors card=0 clock=0\r\n"));
    CHECK(hostCardBegins == 0);
    CHECK(led(50, 16, 0)); // amber: wanted, but it does not run
    press();
    run(100);
    CHECK(led(50, 0, 0)); // red wins
    release();
    run(100);
    CHECK(led(50, 16, 0));
    hostLevel[CD] = LOW;
    for (int i = 0; i < 2; i++)
        hostWrites[i] = hostReads[i] = 0;
    run(4001);
    CHECK(hostCardCs == 6 && hostCardBegins == 1 && hostFileName == "IAQMTEST.BIN" && hostFile.size() == 1024);
    CHECK(hostWrites[0] >= 512000 && hostWrites[1] >= 511000 && hostReads[0] >= 511000 && hostReads[1] >= 511000);
    s = run(1000);
    CHECK(has(s, " card in rounds=1") && has(s, " errors card=0 clock=0\r\n"));
    CHECK(rounds > 1200 && cardErrors == 0 && clockErrors == 0);
    CHECK(led(0, 25, 0));
    const std::vector<uint8_t> before = hostFile;
    bool flushed = true, twoBlocks = true;
    for (int i = 0; i < 4; i++)
    {
        run(1);
        if (step == 2) // both are written, and the next pass reads them
        {
            flushed &= !hostUnflushed;
            twoBlocks &= !std::equal(hostFile.begin(), hostFile.begin() + 512, hostFile.begin() + 512);
        }
    }
    CHECK(flushed && twoBlocks);
    CHECK(before != hostFile); // another pattern each time
    // One wrong byte counts once, on the card and in the clock.
    hostCardFlips = 1;
    ramFlips = 1;
    CHECK(has(run(1000), " errors card=1 clock=1\r\n"));
    for (int i = 0; i < 256; i++) // the time and the SRAM do not touch each other
        badSpi |= i >= CHUNK && sram[i];
    CHECK(!badSpi && reg[5] == 1);
    // A stop does not end it, and neither do the outputs.
    press();
    run(1000);
    const uint32_t then = rounds;
    release();
    run(1000);
    CHECK(rounds > then);
    // A restart goes on with it.
    CHECK(eeprom_read_byte(0) == TEST_ON);
    cardTest = false;
    hostMsStep = 1;
    setup();
    hostMsStep = 0;
    CHECK(cardTest && off());
    run(100);
    // The card comes out, and in again.
    hostLevel[CD] = HIGH;
    CHECK(has(run(1100), " card out rounds="));
    CHECK(hostOpenFiles == 0);
    hostLevel[CD] = LOW;
    const uint32_t at = rounds;
    run(1000);
    CHECK(rounds > at + 200 && hostOpenFiles == 1);
    // A card that does not answer any more: said once a second, tried once, and the
    // watchdog is served.
    hostCardAnswers = false;
    hostCardMs = 2000;
    run(2500);
    hostCardBegins = 0;
    s = run(5000);
    CHECK(has(s, " card NO ANSWER rounds=") && lines(s) >= 4 && s.find(" card in") == std::string::npos);
    CHECK(hostCardBegins == 0 && hostOpenFiles == 0 && cardErrors >= 2);
    CHECK(led(50, 16, 0));
    CHECK(has(send("w", 6000), " card NO ANSWER rounds=0 errors card=0 clock=0\r\n"));
    CHECK(hostCardBegins == 1);
    hostCardAnswers = true;
    send("w", 1000);
    CHECK(rounds > 200);
    // x ends it, also in a stop, and also for the next start.
    press();
    run(10);
    send("x", 1100);
    CHECK(!cardTest && eeprom_read_byte(0) != TEST_ON && hostOpenFiles == 0);
    CHECK(has(run(1000), " card in\r\n"));
    release();
    run(100);
    CHECK(led(0, 25, 0)); // no test, no amber
    CHECK(hostEepromWrites == 2); // w, and x

    // A full transmit buffer: no wait and no half a line. The longest line fits.
    Serial.room = LINE_MAX - 1;
    CHECK(run(3000).empty());
    Serial.room = 191;
    for (int &a : analog)
        a = 1023;
    send("c", 150100);
    run(70000);
    hostLevel[CD] = LOW;
    hostCardAnswers = false;
    send("w", 4000);
    rounds = 4294967295u;
    cardErrors = clockErrors = 65535;
    s = run(1000);
    CHECK(has(s, " card NO ANSWER rounds=4294967295 errors card=65535 clock=65535\r\n"));
    CHECK(s.size() + 1 <= (size_t)LINE_MAX && s.size() > 150);
    CHECK(!badSpi && !hostBusTaken);
    return checkReport("test_firmware");
}
