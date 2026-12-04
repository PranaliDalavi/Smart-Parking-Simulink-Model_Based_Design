#ifndef PARK_SENSOR_H
#define PARK_SENSOR_H
#include <stdint.h>
void park_sensor_init(void);
uint16_t park_sensor_read_cm(void);   /* 0 = no valid echo -> SENSOR_ERROR */
#endif