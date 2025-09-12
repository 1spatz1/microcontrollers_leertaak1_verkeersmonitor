#include "sensor.h"
#include "led.h"
#include "timer.h"

volatile uint32_t last_axle_time = 0;   // Timestamp of first axle
volatile uint8_t axle_detected = 0;     // 0 = waiting for first axle, 1 = first axle detected
volatile uint8_t sensor_triggered = 0;  // Set by ISR

// ============================================================
// SENSOR INTERRUPT (INT0)
// ============================================================
// Triggered when sensor sees a falling edge (high → low)
ISR(INT0_vect) {
    static uint32_t last_interrupt = 0;

    uint32_t now = millis();
    if (now - last_interrupt >= DEBOUNCE_MS) { // Debounce
        sensor_triggered = 1;   // Mark sensor as triggered
        last_interrupt = now;
    }
}

// ============================================================
// INITIALIZE SENSOR PIN AND INTERRUPT
// ============================================================
void InitializeSensor(void) {
    SENSOR_DDR &= ~SENSOR_PINMASK;   // Configure as input
    SENSOR_PORT_OUT |= SENSOR_PINMASK; // Enable pull-up resistor

    // Configure INT0 for falling edge interrupt
    EICRA |= (1<<ISC01);   // ISC01=1, ISC00=0 → falling edge
    EIMSK |= (1<<INT0);    // Enable INT0
}

// ============================================================
// VEHICLE PASSAGE LOGIC
// ============================================================
void vehicle_passed(void) {
    if (sensor_triggered) {
        sensor_triggered = 0;       // Reset flag
        uint32_t now = millis();

        if (!axle_detected) {
            // First axle detected
            axle_detected = 1;
            last_axle_time = now;
        } else {
            // Second axle detected
            if ((now - last_axle_time) <= AXLE_TIMEOUT_MS) {
                vehicle_count = (vehicle_count + 1) & 0x0F;
                display_counter(vehicle_count);
            }
            axle_detected = 0;       // Reset for next vehicle
        }
    }

    // Timeout: reset if second axle takes too long
    if (axle_detected && (millis() - last_axle_time > AXLE_TIMEOUT_MS)) {
        axle_detected = 0;
    }
}
