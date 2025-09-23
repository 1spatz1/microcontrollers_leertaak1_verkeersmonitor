#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>
#include <stdbool.h>

// Segment pin mapping (PB0–PB5, PD7, and PC4)
#define SEG_A   (1 << PB0)
#define SEG_B   (1 << PB1)
#define SEG_C   (1 << PB2)
#define SEG_D   (1 << PB3)
#define SEG_E   (1 << PB4)
#define SEG_F   (1 << PB5)
#define SEG_G   (1 << PD7)
#define SEG_P   (1 << PC4)  // Decimal point
#define SEG_MASK_B (SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F)  // Only PORTB segments
#define SEG_MASK_D (SEG_G)  // Only PORTD segments
#define SEG_MASK_C (SEG_P)  // Only PORTC segments

// Digit select pins (PD4–PD6)
#define DIGIT1  (1 << PD4)
#define DIGIT2  (1 << PD5)
#define DIGIT3  (1 << PD6)
#define DIGIT_MASK (DIGIT1 | DIGIT2 | DIGIT3)

// 4-bit binary counter LEDs (PC0-PC3, PC4 is used for decimal point)
#define LED_BIT0 (1 << PC0)
#define LED_BIT1 (1 << PC1)
#define LED_BIT2 (1 << PC2)
#define LED_BIT3 (1 << PC3)
#define LED_MASK (LED_BIT0 | LED_BIT1 | LED_BIT2 | LED_BIT3)

void display_init(void);
void display_counter(uint8_t count);
void display_speed(float value, bool in_kmh);
void display_clear(void);
void display_off(void);
void display_update(void);

#endif
