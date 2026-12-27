// Host stand-in for the SPI library: a test answers each byte and sees the settings.
#pragma once
#include <Arduino.h>
#define MSBFIRST 1
#define SPI_MODE1 4
struct SPISettings
{
    SPISettings(uint32_t hz = 0, uint8_t order = 0, uint8_t mode = 0) : hz(hz), order(order), mode(mode) {}
    uint32_t hz;
    uint8_t order, mode;
};
inline uint8_t (*hostSpi)(uint8_t out) = nullptr;
struct SPIClass
{
    SPISettings now; // of the transaction that is open
    bool begun = false, open = false;
    void begin() { begun = true; }
    void beginTransaction(SPISettings s) { now = s, open = true; }
    void endTransaction() { open = false; }
    uint8_t transfer(uint8_t v) { return hostSpi(v); }
};
inline SPIClass SPI;
