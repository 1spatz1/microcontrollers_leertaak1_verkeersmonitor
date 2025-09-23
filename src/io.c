#include "io.h"
#include "timer.h"
#include <avr/io.h>

static uint8_t prev_state_s1 = 1;
static uint8_t prev_state_s2 = 1;
static uint8_t prev_state_button = 1;
static uint32_t last_trigger_s1 = 0;
static uint32_t last_trigger_s2 = 0;
static uint32_t last_trigger_button = 0;

void io_init(void) {
    // Configure PD2, PD3 as inputs with internal pull-ups (sensors active-low)
    DDRD &= ~(1 << PD2);
    PORTD |= (1 << PD2);

    DDRD &= ~(1 << PD3);
    PORTD |= (1 << PD3);

    // Optional reset button on PC5 (input with pull-up)
    DDRC &= ~(1 << PC5);
    PORTC |= (1 << PC5);
}

bool sensor_triggered(uint8_t sensor_id) {
    uint32_t now = millis();
    
    if (sensor_id == SENSOR1) {
        uint8_t current = (PIND & (1 << PD2)) ? 1 : 0;
        bool triggered = (prev_state_s1 == 1 && current == 0);
        
        // Debouncing: ignore triggers within 50ms of last trigger
        if (triggered && (now - last_trigger_s1) >= 50) {
            last_trigger_s1 = now;
            prev_state_s1 = current;
            return true;
        }
        prev_state_s1 = current;
        return false;
    } else if (sensor_id == SENSOR2) {
        uint8_t current = (PIND & (1 << PD3)) ? 1 : 0;
        bool triggered = (prev_state_s2 == 1 && current == 0);
        
        // Debouncing: ignore triggers within 50ms of last trigger
        if (triggered && (now - last_trigger_s2) >= 50) {
            last_trigger_s2 = now;
            prev_state_s2 = current;
            return true;
        }
        prev_state_s2 = current;
        return false;
    }
    return false;
}

bool button_pressed(void) {
    uint32_t now = millis();
    uint8_t current = (PINC & (1 << PC5)) ? 1 : 0;  // Read current state
    bool pressed = (prev_state_button == 1 && current == 0);  // Edge detection
    
    // Debouncing: ignore presses within 200ms of last press
    if (pressed && (now - last_trigger_button) >= 200) {
        last_trigger_button = now;
        prev_state_button = current;
        return true;
    }
    prev_state_button = current;
    return false;
}

bool button_held(void) {
    // Simple state reading for long press detection (no debouncing needed)
    return !(PINC & (1 << PC5));   // active-low
}
