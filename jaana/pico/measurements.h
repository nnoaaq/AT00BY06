#ifndef MEASUREMENTS_H
#define MEASUREMENTS_H

#include <stdint.h>

#define MAX_MEASUREMENTS 5

typedef struct {
    float dht_temperature;
    float ds18b20_temperature;
    float humidity;
    uint32_t timestamp;
} measurement_t;

int get_measurement_count(void);
void reset_measurement_count(void);
void save_measurement(float temperature, float humidity, float temperature2, measurement_t *measurements);
#endif