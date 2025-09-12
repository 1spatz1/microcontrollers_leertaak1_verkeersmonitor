#include <avr/io.h>
#include <avr/interrupt.h>
#include "led.h"
#include "sensor.h"
#include "timer.h"

volatile uint8_t vehicle_count = 0;  // Current vehicle count

int main(void) {
    cli();                  // Disable interrupts during setup
    InitializeLEDs();       // Set up LED pins
    InitializeSensor();     // Set up sensor pin and interrupt
    init_timer0();          // Start timer for millis()
    sei();                  // Enable interrupts globally

    display_counter(vehicle_count); // Initialize LEDs to 0

    while (1) {
        vehicle_passed();   // Continuously check for vehicle passage
    }
}
