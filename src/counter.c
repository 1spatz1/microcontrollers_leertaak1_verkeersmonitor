#include "counter.h"
#include "timer.h"
#include <avr/io.h>

static uint8_t counter = 0;

// state for counting: we expect two axles (sensor1 then sensor2) within 1 second
static uint32_t first_axle_time = 0;
static bool waiting_for_second_axle = false;

void counter_init(void) {
    counter = 0;
    first_axle_time = 0;
    waiting_for_second_axle = false;
}

static void increment_counter(void) {
    counter = (counter + 1) & 0x0F; // 0..15 wrap
}

uint8_t counter_get(void) {
    return counter;
}

bool counter_handle_axle(uint8_t sensor_id) {
    uint32_t now = millis();

    if (sensor_id == 0) { // SENSOR1 = first axle
        // start waiting for second axle
        first_axle_time = now;
        waiting_for_second_axle = true;
        return false;
    } else if (sensor_id == 1) { // SENSOR2
        if (waiting_for_second_axle) {
            if ((now - first_axle_time) < 1000) {
                // valid vehicle -> increment
                increment_counter();
                waiting_for_second_axle = false;
                first_axle_time = 0;
                return true;
            } else {
                // timeout -> discard
                waiting_for_second_axle = false;
                first_axle_time = 0;
                return false;
            }
        } else {
            // sensor2 without prior sensor1 -> ignore (FO FE.11)
            return false;
        }
    }
    return false;
}
