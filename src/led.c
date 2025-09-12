#include "led.h"

// ============================================================
// INITIALIZE LED PINS
// ============================================================
void InitializeLEDs(void) {
    // Configure LEDs as output
    LED_DDR |= LED_MASK;
}

// ============================================================
// DISPLAY VEHICLE COUNT ON LEDs
// ============================================================
void display_counter(uint8_t count) {
    count &= 0x0F;  // Keep only lowest 4 bits (0-15)
    // Clear LED bits, then set LEDs according to count
    LED_PORT_OUT = (LED_PORT_OUT & LED_MASK_CLEAR) | (count & LED_MASK);
}
