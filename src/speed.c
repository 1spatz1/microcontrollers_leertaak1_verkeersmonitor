#include "speed.h"
#include "timer.h"

#define DEFAULT_DISTANCE 0.6f   // distance between tubes in meters

static uint32_t start_time = 0;
static float last_speed = 0.0f;
static bool has_value = false;
static bool measuring = false;

void speed_init(void) {
    start_time = 0;
    last_speed = 0.0f;
    has_value = false;
    measuring = false;
}

void speed_start(void) {
    start_time = millis();
    measuring = true;
    has_value = false;
}

void speed_stop(void) {
    if (measuring) {
        uint32_t dt = millis() - start_time;
        
        // Reject if time is too short (< 100ms) or too long (> 1000ms)
        // if (dt < 100 || dt > 1000) {
        //     has_value = false;
        //     measuring = false;
        //     return;
        // }
        
        // Calculate speed: distance / time
        float time_seconds = dt / 1000.0f;
        float speed_ms = DEFAULT_DISTANCE / time_seconds;  // m/s
        
        // Validate speed is within realistic range (0.1 - 10 km/h)
        float speed_kmh = speed_ms * 3.6f;
        if (speed_kmh < 0.2f || speed_kmh > 10.0f) {
            has_value = false;
            measuring = false;
            return;
        }
        
        last_speed = speed_ms;
        has_value = true;
        measuring = false;
    }
}

float speed_get(bool in_kmh) {
    if (!has_value) return 0.0f;
    return in_kmh ? (last_speed * 3.6f) : last_speed;
}

bool speed_has_value(void) {
    return has_value;
}

void speed_reset(void) {
    has_value = false;
    last_speed = 0.0f;
    measuring = false;
}
