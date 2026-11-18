#pragma once

#include <stdint.h>
#include <deque>
#include <vector>

#define _BV(bit) (1U << (bit))
#define PB0 0
#define PB1 1
#define PB2 2
#define PB3 3
#define PC4 4
#define PC5 5
#define U2X0 1
#define UDRE0 5
#define TXEN0 3
#define UCSZ00 1
#define UCSZ01 2
#define WGM01 1
#define CS00 0
#define CS01 1
#define OCF0A 1
#define OCIE0A 1
#define CS11 1
#define OCF1A 1
#define OCF1B 2
#define OCIE1A 1
#define OCIE1B 2
#define PCINT2 2
#define PCIF0 0
#define PCIE0 0
#define TWINT 7
#define TWEA 6
#define TWSTA 5
#define TWSTO 4
#define TWEN 2

inline uint8_t SREG = 0x80;
inline uint8_t DDRC = 0, PORTC = 0;
inline uint8_t DDRD = 0, PORTD = 0, PIND = 0;
inline uint8_t DDRB = 0, PORTB = 0, PINB = 0;
inline uint8_t UCSR0A = 0, UCSR0B = 0, UCSR0C = 0, UBRR0H = 0, UBRR0L = 0, UDR0 = 0;
inline uint8_t TCCR0A = 0, TCCR0B = 0, TCNT0 = 0, OCR0A = 0, TIMSK0 = 0;
inline uint8_t TCCR1A = 0, TCCR1B = 0, TIMSK1 = 0, PCMSK0 = 0, PCICR = 0;
inline uint16_t TCNT1 = 0, OCR1A = 0, OCR1B = 0;

struct FlagRegister {
    uint8_t value = 0;
    operator uint8_t() const { return value; }
    void operator=(uint8_t clear) { value &= uint8_t(~clear); }
    void raise(uint8_t flags) { value |= flags; }
};
inline FlagRegister TIFR0, TIFR1, PCIFR;
