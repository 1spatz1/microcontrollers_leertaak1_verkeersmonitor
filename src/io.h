#ifndef IO_H
#define IO_H

#include <stdbool.h>
#include <stdint.h>

#define SENSOR1 0
#define SENSOR2 1

#define BUTTON_PIN (1 << PC5)

void io_init(void);
bool sensor_triggered(uint8_t sensor_id);
bool button_pressed(void);
bool button_held(void);

#endif
