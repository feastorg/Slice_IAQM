// Host stand-in: the EEPROM is erased at first, and counts its writes.
#pragma once
#include <stdint.h>
inline uint8_t hostEeprom[4] = {0xFF, 0xFF, 0xFF, 0xFF};
inline int hostEepromWrites = 0;
inline uint8_t eeprom_read_byte(const uint8_t *at) { return hostEeprom[(uintptr_t)at]; }
inline void eeprom_update_byte(uint8_t *at, uint8_t v)
{
    hostEepromWrites += hostEeprom[(uintptr_t)at] != v;
    hostEeprom[(uintptr_t)at] = v;
}
