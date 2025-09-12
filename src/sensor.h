#ifndef SENSOR_H
#define SENSOR_H

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

// ============================================================
// SENSOR DEFINITIONS
// ============================================================
#define SENSOR_PIN PD2                  // Sensor connected to PD2 (INT0)
#define SENSOR_PINMASK (1<<SENSOR_PIN)
#define SENSOR_PORT_IN PIND
#define SENSOR_PORT_OUT PORTD
#define SENSOR_DDR DDRD

#define AXLE_TIMEOUT_MS 1000            // Max time between front/rear axle
#define DEBOUNCE_MS 20                  // Debounce time

// ============================================================
// GLOBAL VARIABLES
// ============================================================
extern volatile uint8_t vehicle_count;

// ============================================================
// FUNCTION PROTOTYPES
// ============================================================
void InitializeSensor(void);
void vehicle_passed(void);

#endif
