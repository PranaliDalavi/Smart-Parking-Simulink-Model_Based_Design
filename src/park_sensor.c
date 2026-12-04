#include "park_sensor.h"
#include "hcsr04_sensor.h"

extern TIM_HandleTypeDef htim2;          /* defined in CubeMX-generated main.c */
static uint8_t sensor_ok = 0U;

void park_sensor_init(void)
{
    sensor_ok = (hcsr04_init(&htim2) == HCSR04_OK) ? 1U : 0U;
}

uint16_t park_sensor_read_cm(void)
{
    uint32_t d = 0U;
    if (sensor_ok != 0U) {
        d = hcsr04_measure_cm();
    }
    if (d > 0xFFFFU) {
        d = 0xFFFFU;                      /* saturate to uint16 */
    }
    return (uint16_t)d;
}