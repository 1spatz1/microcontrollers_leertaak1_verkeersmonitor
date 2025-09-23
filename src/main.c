#include <avr/io.h>
#include <avr/interrupt.h>
#include "timer.h"
#include "counter.h"
#include "display.h"
#include "speed.h"
#include "io.h"

int main(void) {
    timer_init();
    io_init();
    counter_init();
    speed_init();
    display_init();
    
    // Initialize binary LEDs to show counter value 0
    display_counter(counter_get());
    // Initialize 7-segment display to be clear (waiting for speed)
    display_clear();
    
    sei();  // enable interrupts

    bool unit_kmh = true; // default display in km/h
    uint32_t last_display_ms = 0;
    uint32_t speed_display_time = 0;
    bool showing_speed = false;
    bool button_was_pressed = false;
    uint32_t button_press_start = 0;

    while (1) {
        // Handle button press for unit switching and counter reset
        bool button_held_now = button_held();
        if (button_held_now && !button_was_pressed) {
            // Button just pressed - start timing for long press
            button_press_start = millis();
        } else if (!button_held_now && button_was_pressed) {
            // Button just released
            uint32_t press_duration = millis() - button_press_start;
            if (press_duration >= 2000) {
                // Long press (2+ seconds) - reset counter
                counter_init();  // Reset counter to 0
                display_counter(counter_get());  // Update LED display
            } else if (press_duration >= 50) {
                // Short press - toggle unit
                unit_kmh = !unit_kmh; // Toggle between km/h and m/s
                // If currently showing speed, update display with new unit
                if (showing_speed && speed_has_value()) {
                    float v = speed_get(unit_kmh);
                    display_speed(v, unit_kmh);
                }
            }
        }
        button_was_pressed = button_held_now;

        // Check if speed display should clear (after 5 seconds)
        // Disabled: speed now stays displayed until next measurement starts
        // if (showing_speed && (millis() - speed_display_time) > 5000) {
        //     showing_speed = false;
        //     // Clear the 7-segment display
        //     display_clear();
        // }

        // Read sensors once per loop (edge-detection inside)
        bool s1 = sensor_triggered(SENSOR1);
        bool s2 = sensor_triggered(SENSOR2);

        // --- Handle sensor 1 (front tube)
        if (s1) {
            // start speed measurement and turn off display during measurement
            speed_start();
            display_off();  // Turn off all segments during measurement
            showing_speed = false;  // Stop any previous speed timeout
            // inform counter about axle (but don't update display yet)
            counter_handle_axle(SENSOR1);
        }

        // --- Handle sensor 2 (rear tube)
        if (s2) {
            // stop speed measurement and calculate
            speed_stop();
            if (speed_has_value()) {
                // Display the actual speed using current unit setting
                display_speed(speed_get(unit_kmh), unit_kmh);
                showing_speed = true;
                speed_display_time = millis();
            } else {
                // Speed measurement failed (out of range or invalid timing)
                display_clear(); // Show "000" instead of old value
                showing_speed = false;
            }

            // inform counter about axle
            if (counter_handle_axle(SENSOR2)) {
                // Vehicle completely passed -> update binary LEDs for counter
                display_counter(counter_get());
            }
        }

        // Periodic display multiplex update (~every 2 ms)
        if ((millis() - last_display_ms) >= 2) {
            display_update();
            last_display_ms = millis();
        }
    }
}