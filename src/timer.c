#include "timer.h"
#include <avr/io.h>
#include <avr/interrupt.h>

volatile uint32_t system_millis = 0;

void timer_init(void) {
    // Timer0 CTC mode, compare interrupt every 1 ms (16 MHz CPU assumed)
    TCCR0A = (1 << WGM01);
    TCCR0B = (1 << CS01) | (1 << CS00); // prescaler 64
    OCR0A = 249; // (16MHz/64)/1000 - 1 = 249
    TIMSK0 = (1 << OCIE0A);
}

ISR(TIMER0_COMPA_vect) {
    system_millis++;
}

uint32_t millis(void) {
    uint32_t ms;
    cli();
    ms = system_millis;
    sei();
    return ms;
}
