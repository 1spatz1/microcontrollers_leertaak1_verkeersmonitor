#ifndef LED_H
#define LED_H

#include <avr/io.h>
#include <stdint.h>

// ============================================================
// LED PIN DEFINITIONS
// ============================================================
#define LED1       PC0                  // LED1 connected to pin PC0
#define LED2       PC1                  // LED2 connected to pin PC1
#define LED3       PC2                  // LED3 connected to pin PC2
#define LED4       PC3                  // LED4 connected to pin PC3
#define LED_MASK   ((1<<LED1)|(1<<LED2)|(1<<LED3)|(1<<LED4))
#define LED_MASK_CLEAR (~LED_MASK)
#define LED_PORT_OUT PORTC
#define LED_DDR DDRC

// ============================================================
// FUNCTION PROTOTYPES
// ============================================================
void InitializeLEDs(void);
void display_counter(uint8_t count);

#endif
