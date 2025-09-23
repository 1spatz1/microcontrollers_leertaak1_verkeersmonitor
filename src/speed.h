#ifndef SPEED_H
#define SPEED_H

#include <stdint.h>
#include <stdbool.h>

void speed_init(void);
void speed_start(void);
void speed_stop(void);
float speed_get(bool in_kmh);
bool speed_has_value(void);
void speed_reset(void);
void speed_set_distance(float new_distance);
float speed_get_distance(void);

#endif
