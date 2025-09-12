#include "timer.h"

volatile uint32_t system_millis = 0;  // Global millisecond counter

// ============================================================
// TIMER0 INTERRUPT: CALLED EVERY 1ms
// ============================================================
ISR(TIMER0_COMPA_vect) {
    system_millis++; // Increment millisecond counter
}

// ============================================================
// RETURN SYSTEM TIME IN MILLISECONDS
// ============================================================
uint32_t millis(void) {
    uint32_t ms;
    cli();           // Disable interrupts temporarily
    ms = system_millis;
    sei();           // Re-enable interrupts
    return ms;
}

// ============================================================
// INITIALIZE TIMER0 (1ms TICK)
// ============================================================
void init_timer0(void) {
    TCCR0A = (1 << WGM01);                 // CTC mode
    TCCR0B = (1 << CS01) | (1 << CS00);    // Prescaler 64
    OCR0A = 249;                            // Compare match every 1ms (16MHz clock)
    TIMSK0 |= (1 << OCIE0A);                // Enable compare match interrupt
}
