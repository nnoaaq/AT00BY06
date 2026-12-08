#ifndef AWS_H
#define AWS_H

#include <stdbool.h>
#include "measurements.h"

void process_and_send_measurements(const char *dht_id, const char *ds_id, measurement_t *measurements);

#endif