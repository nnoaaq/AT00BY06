#ifndef SENSOR_TASK_H
#define SENSOR_TASK_H

#include "onewire_library.h"
#include "measurements.h"

void run_sensor_measurement_cycle(OW *ow, measurement_t *measurements);
void suorita_tehtava(float temp);

#endif