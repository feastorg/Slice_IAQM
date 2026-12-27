// Host stand-in for the SD library: one file, and the faults of a card.
#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <string.h>
#include <string>
#include <vector>
enum { O_READ = 1, O_WRITE = 2, O_CREAT = 0x10 };

inline bool hostCardAnswers = true;
inline unsigned long hostCardMs = 0; // a card that does not answer takes this long
inline int hostCardFlips = 0;        // so many of the next reads give a wrong byte
inline std::vector<uint8_t> hostFile;
inline std::string hostFileName;
inline int hostCardBegins = 0, hostCardCs = -1, hostOpenFiles = 0;
inline int hostWrites[2], hostReads[2]; // bytes of the two blocks
inline bool hostUnflushed = false;
inline bool hostBusTaken = false; // another chip had the SPI bus at a transfer
inline void hostCardUses() { hostBusTaken |= SPI.open || hostLevel[10] == LOW; }

class File
{
public:
    bool on = false;
    size_t at = 0;
    explicit operator bool() const { return on; }
    bool ok()
    {
        hostCardUses();
        if (!hostCardAnswers)
            hostMs += hostCardMs;
        return on && hostCardAnswers;
    }
    bool seek(uint32_t to) { at = to; return on && at <= hostFile.size(); }
    size_t write(const uint8_t *d, size_t n)
    {
        if (!ok())
            return 0;
        if (hostFile.size() < at + n)
            hostFile.resize(at + n);
        memcpy(&hostFile[at], d, n);
        hostWrites[at / 512 & 1] += n;
        at += n;
        hostUnflushed = true;
        return n;
    }
    int read(void *d, uint16_t n)
    {
        if (!ok() || at + n > hostFile.size())
            return -1;
        memcpy(d, &hostFile[at], n);
        if (hostCardFlips)
            hostCardFlips--, ((uint8_t *)d)[n - 1] ^= 1;
        hostReads[at / 512 & 1] += n;
        at += n;
        return n;
    }
    void flush() { hostUnflushed = false; }
    void close()
    {
        hostOpenFiles -= on;
        on = false;
    }
};

struct SDClass
{
    bool begin(uint8_t cs)
    {
        hostCardUses();
        hostCardBegins++;
        hostCardCs = cs;
        if (!hostCardAnswers)
            hostMs += hostCardMs;
        return hostCardAnswers;
    }
    File open(const char *name, uint8_t mode)
    {
        File f;
        f.on = hostCardAnswers && mode == (O_READ | O_WRITE | O_CREAT);
        hostFileName = name;
        hostOpenFiles += f.on;
        return f;
    }
};
inline SDClass SD;
