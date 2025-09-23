#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "timer.h"
#include "counter.h"
#include "display.h"
#include "speed.h"
#include "io.h"

// Serial communication setup
void serial_init(void) {
    // Set baud rate to 9600 (UBRR = F_CPU/16/baud - 1)
    // For 16MHz: UBRR = 16000000/16/9600 - 1 = 103
    UBRR0H = 0;
    UBRR0L = 103;
    // Enable transmitter and receiver
    UCSR0B = (1 << TXEN0) | (1 << RXEN0);
    // Set frame format: 8 data bits, 1 stop bit
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);
}

void serial_write_char(char c) {
    // Wait for empty transmit buffer
    while (!(UCSR0A & (1 << UDRE0)));
    // Put data into buffer
    UDR0 = c;
}

void serial_write_string(const char* str) {
    while (*str) {
        serial_write_char(*str++);
    }
}

bool serial_available(void) {
    return (UCSR0A & (1 << RXC0));
}

char serial_read_char(void) {
    // Non-blocking read - only call this when serial_available() returns true
    return UDR0;
}

// Command buffer for serial input
static char command_buffer[32];
static uint8_t buffer_index = 0;

void process_serial_command(void) {
    if (serial_available()) {
        char c = serial_read_char();
        
        if (c == '\r' || c == '\n') {
            // End of command - process it
            command_buffer[buffer_index] = '\0';
            
            if (strncmp(command_buffer, "SET_DISTANCE ", 13) == 0) {
                // Extract distance value
                float new_distance = atof(&command_buffer[13]);
                
                if (new_distance >= 0.1f && new_distance <= 2.0f) {
                    speed_set_distance(new_distance);
                    serial_write_string("Distance set to ");
                    
                    // Convert float to string manually
                    int whole = (int)new_distance;
                    int decimal = (int)((new_distance - whole) * 100 + 0.5f);
                    char response[20];
                    sprintf(response, "%d.%02d meters\r\n", whole, decimal);
                    serial_write_string(response);
                } else {
                    serial_write_string("Error: Distance must be between 0.1 and 2.0 meters\r\n");
                }
            } else if (strcmp(command_buffer, "GET_DISTANCE") == 0) {
                float current_distance = speed_get_distance();
                int whole = (int)current_distance;
                int decimal = (int)((current_distance - whole) * 100 + 0.5f);
                char response[30];
                sprintf(response, "Current distance: %d.%02d meters\r\n", whole, decimal);
                serial_write_string(response);
            } else if (strcmp(command_buffer, "HELP") == 0) {
                serial_write_string("Available commands:\r\n");
                serial_write_string("SET_DISTANCE <value> - Set distance between sensors (0.1-2.0m)\r\n");
                serial_write_string("GET_DISTANCE - Get current distance setting\r\n");
                serial_write_string("HELP - Show this help\r\n");
            } else if (strlen(command_buffer) > 0) {
                serial_write_string("Unknown command. Type HELP for available commands.\r\n");
            }
            
            buffer_index = 0;
        } else if (buffer_index < sizeof(command_buffer) - 1) {
            // Add character to buffer
            command_buffer[buffer_index++] = c;
        }
    }
}

int main(void) {
    timer_init();
    io_init();
    counter_init();
    speed_init();
    display_init();
    serial_init();
    
    // Initialize binary LEDs to show counter value 0
    display_counter(counter_get());
    // Initialize 7-segment display to be clear (waiting for speed)
    display_clear();
    
    sei();  // enable interrupts

    // Send startup message
    serial_write_string("Vehicle Speed Monitor v1.0\r\n");
    serial_write_string("Type HELP for available commands\r\n");

    bool unit_kmh = true; // default display in km/h
    uint32_t last_display_ms = 0;
    uint32_t speed_display_time = 0;
    bool showing_speed = false;
    bool button_was_pressed = false;
    uint32_t button_press_start = 0;
    uint32_t last_serial_check = 0;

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

        // Process serial commands (only check every 10ms to avoid blocking)
        if ((millis() - last_serial_check) >= 10) {
            process_serial_command();
            last_serial_check = millis();
        }

        // Periodic display multiplex update (~every 2 ms)
        if ((millis() - last_display_ms) >= 2) {
            display_update();
            last_display_ms = millis();
        }
    }
}