#ifndef TEMPSENSOR_H
#define TEMPSENSOR_H

#include <stdbool.h>
#include <stdint.h>

bool TempSensor_Initialize(void);

bool TempSensor_Read(int32_t *temperature);

#endif