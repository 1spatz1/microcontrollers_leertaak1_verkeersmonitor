#ifndef TIMER_H
#define TIMER_H

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

// ============================================================
// TIMER0 FUNCTION PROTOTYPES
// ============================================================
void init_timer0(void);
uint32_t millis(void);

#endif
