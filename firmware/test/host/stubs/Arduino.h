// Host stand-in for the Arduino core: the calls the firmware makes, no more.
// A test sets the pins and the clock and reads what the firmware printed.
#pragma once
#include <stdint.h>
#include <string>
#include <type_traits>

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define CHANGE 1
enum { A0 = 14, A1, A6 = 20, A7 };

// millis() returns hostMs and then adds hostMsStep, so a wait loop can end.
inline unsigned long hostMs = 0;
inline unsigned long hostMsStep = 0;
inline int hostLevel[22]; // what digitalRead sees, and the last digitalWrite to an output
// The last pinMode, -1 before the first.
inline int hostMode[22] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                           -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
inline int hostWritten[22]; // the last digitalWrite: on an input it is the pull-up
inline void (*hostOnRead)() = nullptr;
inline void (*hostBeforePin)(uint8_t pin, int level) = nullptr;
inline void (*hostOnMode)(uint8_t pin, int mode) = nullptr;
inline void (*hostIsr)() = nullptr; // of attachInterrupt()
inline int hostIsrPin = -1, hostIsrMode = -1;
inline bool hostMasked = false, hostIsrPending = false;
// A change of the pin that has the interrupt.
inline void hostEdge()
{
    if (hostMasked)
        hostIsrPending = true;
    else if (hostIsr)
        hostIsr();
}

inline unsigned long millis() { const unsigned long t = hostMs; hostMs += hostMsStep; return t; }
inline void noInterrupts() { hostMasked = true; }
inline void interrupts()
{
    hostMasked = false;
    if (hostIsrPending)
    {
        hostIsrPending = false;
        hostEdge();
    }
}
#define digitalPinToInterrupt(pin) (pin)
inline void attachInterrupt(uint8_t pin, void (*isr)(), int mode)
{
    hostIsrPin = pin;
    hostIsrMode = mode;
    hostIsr = isr;
}
inline void pinMode(uint8_t pin, uint8_t mode)
{
    if (hostOnMode)
        hostOnMode(pin, mode);
    hostMode[pin] = mode;
    if (mode == OUTPUT)
        hostLevel[pin] = hostWritten[pin];
}
inline int digitalRead(uint8_t pin)
{
    if (hostOnRead)
        hostOnRead();
    return hostLevel[pin];
}
inline void digitalWrite(uint8_t pin, uint8_t level)
{
    if (hostBeforePin)
        hostBeforePin(pin, level);
    hostWritten[pin] = level;
    if (hostMode[pin] == OUTPUT)
        hostLevel[pin] = level;
}

inline int (*hostAnalog)(uint8_t pin) = nullptr;
inline int analogRead(uint8_t pin) { return hostAnalog(pin); }

class __FlashStringHelper;
#define F(s) reinterpret_cast<const __FlashStringHelper *>(s)

#define SERIAL_RX_BUFFER_SIZE 64 // holds 63 bytes; `in` is not limited
class HardwareSerial
{
public:
    std::string in, out;
    unsigned long baud = 0;
    int room = 191; // what availableForWrite() says
    void begin(unsigned long b) { baud = b; }
    // A byte can come right after the firmware asked for one: this may add it.
    void (*onAvailable)() = nullptr;
    int available()
    {
        const int n = (int)in.size();
        if (onAvailable)
            onAvailable();
        return n;
    }
    int read()
    {
        if (in.empty())
            return -1;
        const int c = (unsigned char)in[0];
        in.erase(0, 1);
        return c;
    }
    int availableForWrite() { return room; }
    void print(const __FlashStringHelper *s) { out += reinterpret_cast<const char *>(s); }
    void print(char c) { out += c; }
    template <typename T, typename = std::enable_if_t<std::is_integral<T>::value>>
    void print(T v) { out += std::to_string(v); }
    void println() { out += "\r\n"; }
};
inline HardwareSerial Serial;
