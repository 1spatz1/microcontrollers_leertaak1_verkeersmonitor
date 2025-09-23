#include "display.h"
#include <avr/io.h>
#include <stdio.h>
#include <stdint.h>

// 3-digit buffer (plus null terminator). Use right-aligned numbers.
static char buffer[4] = "000";
static uint8_t current_digit = 0;
static bool decimal_point_enabled = false;

// Segment encoding for digits 0..9 (segments a..g); active-high for common cathode.
// We build patterns using SEG_* defines directly (no inversion needed).
static const uint8_t segment_map[10] = {
    (SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F),            // 0
    (SEG_B | SEG_C),                                            // 1
    (SEG_A | SEG_B | SEG_D | SEG_E | SEG_G),                    // 2
    (SEG_A | SEG_B | SEG_C | SEG_D | SEG_G),                    // 3
    (SEG_B | SEG_C | SEG_F | SEG_G),                            // 4
    (SEG_A | SEG_C | SEG_D | SEG_F | SEG_G),                    // 5
    (SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G),            // 6
    (SEG_A | SEG_B | SEG_C),                                    // 7
    (SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G),    // 8
    (SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G)             // 9
};

// void display_init(void) {
//     // Configure segment pins as outputs (PB0..PB6)
//     DDRB |= SEG_MASK;
//     // Configure digit select pins as outputs (PD4..PD6)
//     DDRD |= DIGIT_MASK;
//     // Ensure all digits off initially
//     PORTD &= ~DIGIT_MASK;
//     // And segments off (inactive = HIGH because active-low)
//     PORTB |= SEG_MASK;
// }

void display_init(void) {
    // Configure segment pins as outputs 
    // PB0-PB5 for segments A-F
    DDRB |= SEG_MASK_B;
    
    // PD7 for segment G
    DDRD |= SEG_MASK_D;
    
    // PC4 for decimal point
    DDRC |= SEG_MASK_C;
    
    // Configure digit select pins as outputs (PD4-PD6)
    DDRD |= DIGIT_MASK;
    
    // Ensure all digits off initially (HIGH = OFF for active-low digits)
    PORTD |= DIGIT_MASK;
    
    // Configure 4-bit binary counter LEDs as outputs (PC0-PC3)
    DDRC |= LED_MASK;
    
    // Ensure all digits off initially
    PORTD &= ~DIGIT_MASK;
    
    // Ensure all LEDs off initially
    PORTC &= ~LED_MASK;
    
    // Ensure decimal point off initially (LOW = OFF for common cathode)
    PORTC &= ~SEG_MASK_C;
    
    // And segments off (LOW = off for active-high common cathode)
    PORTB &= ~SEG_MASK_B;  // Turn off segments A-F
    PORTD &= ~SEG_MASK_D;  // Turn off segment G
}

static void int_to_buffer_right_aligned(int value) {
    // Clamp to range 0..999
    if (value < 0) value = 0;
    if (value > 999) value = 999;
    // Right aligned: fill with digits
    buffer[0] = '0' + (value / 100) % 10;
    buffer[1] = '0' + (value / 10) % 10;
    buffer[2] = '0' + (value % 10);
}

void display_counter(uint8_t count) {
    // Update ONLY the 4-bit binary LEDs (not the 7-segment display)
    // Preserve the current state of PC4 (decimal point)
    uint8_t pc4_state = PORTC & SEG_P;  // Save decimal point state
    
    // Clear only the LED bits (PC0-PC3), preserve PC4
    PORTC &= ~LED_MASK;
    PORTC |= pc4_state;  // Restore decimal point state first
    
    // Set LEDs based on binary representation of count (4 bits = 0-15)
    uint8_t binary_value = count & 0x0F; // Ensure only 4 bits
    
    if (binary_value & 0x01) PORTC |= LED_BIT0; // Bit 0 (LSB)
    if (binary_value & 0x02) PORTC |= LED_BIT1; // Bit 1
    if (binary_value & 0x04) PORTC |= LED_BIT2; // Bit 2
    if (binary_value & 0x08) PORTC |= LED_BIT3; // Bit 3 (MSB)
}

void display_speed(float value, bool in_kmh) {
    // Display in XX.X format by converting to integer representation
    // Example: 19.8 km/h becomes 198, displayed as "19.8" with decimal point
    // Example: 5.2 m/s becomes 52, displayed as "05.2" with decimal point
    
    // Simply multiply by 10 and round to get integer for XX.X format
    int val = (int)(value * 10.0f + 0.5f);
    
    // Clamp to 3-digit display limit (max 99.9)
    if (val > 999) val = 999;
    
    int_to_buffer_right_aligned(val);
    decimal_point_enabled = true;
}

void display_clear(void) {
    // Clear the 7-segment display and disable decimal point
    int_to_buffer_right_aligned(0);
    decimal_point_enabled = false;
}

void display_off(void) {
    // Turn off all segments and decimal point (measurement in progress)
    buffer[0] = ' ';  // Use space character to indicate "off"
    buffer[1] = ' ';
    buffer[2] = ' ';
    decimal_point_enabled = false;
}

void display_update(void) {
    // Turn off all digits first (HIGH = OFF for active-low digits)
    PORTD |= DIGIT_MASK;
    
    // Turn off all segments first
    PORTB &= ~SEG_MASK_B;  // Clear segments A-F on PORTB
    PORTD &= ~SEG_MASK_D;  // Clear segment G on PORTD
    // Turn OFF decimal point first (LOW = OFF for common cathode segments)
    PORTC &= ~SEG_P;

    // Get the character for current digit (0, 1, or 2)
    char c = buffer[current_digit];
    
    // Only proceed if it's a valid digit
    if (c >= '0' && c <= '9') {
        uint8_t digit_value = c - '0';
        uint8_t pattern = segment_map[digit_value];
        
        // Set segments A-F on PORTB
        PORTB |= (pattern & SEG_MASK_B);
        
        // Set segment G on PORTD if needed
        if (pattern & SEG_G) {
            PORTD |= SEG_G;
        }
        
        // Enable the current digit and control decimal point precisely
        // Note: Digits are active-LOW, but decimal point follows segment logic (HIGH = ON)
        switch (current_digit) {
            case 0: 
                PORTD &= ~DIGIT1;  // Active-LOW: turn ON digit 1
                // Decimal point should always be OFF for first digit
                PORTC &= ~SEG_P;  // LOW = OFF (for segments)
                break;  // First digit (hundreds)
            case 1: 
                PORTD &= ~DIGIT2;  // Active-LOW: turn ON digit 2
                // Decimal point ON ONLY for digit 1 when enabled (shows XX.X format)
                if (decimal_point_enabled) {
                    PORTC |= SEG_P;  // HIGH = ON (for segments)
                } else {
                    PORTC &= ~SEG_P;  // LOW = OFF (for segments)
                }
                break;  // Second digit (tens) - decimal point after this digit
            case 2: 
                PORTD &= ~DIGIT3;  // Active-LOW: turn ON digit 3
                // Decimal point should always be OFF for third digit
                PORTC &= ~SEG_P;  // LOW = OFF (for segments)
                break;  // Third digit (ones)
        }
    } else if (c == ' ') {
        // Space character = turn off all segments for this digit, but still enable the digit
        // This creates a "blank" digit during measurement
        switch (current_digit) {
            case 0: 
                PORTD &= ~DIGIT1;  // Active-LOW: turn ON digit 1
                break;
            case 1: 
                PORTD &= ~DIGIT2;  // Active-LOW: turn ON digit 2
                break;
            case 2: 
                PORTD &= ~DIGIT3;  // Active-LOW: turn ON digit 3
                break;
        }
        // All segments and decimal point remain OFF (already turned off above)
    } else {
        // If no valid character, ensure decimal point is off (LOW = OFF for segments)
        PORTC &= ~SEG_P;
    }

    // Move to next digit
    current_digit++;
    if (current_digit > 2) {
        current_digit = 0;
    }
}
