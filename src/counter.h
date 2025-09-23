#ifndef COUNTER_H
#define COUNTER_H

#include <stdint.h>
#include <stdbool.h>

void counter_init(void);
uint8_t counter_get(void);
bool counter_handle_axle(uint8_t sensor_id); // return true when a vehicle was counted

#endif
