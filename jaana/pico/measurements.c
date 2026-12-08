#include "measurements.h"
#include <string.h>
#include <stdio.h>
#include "ntp.h"

static int measurement_count = 0;
// Haetaan mittaussyklin kohta
int get_measurement_count(void)
{
    return measurement_count;
}
// Nollataan tallennettujen kierrosten määrä
void reset_measurement_count(void)
{
    measurement_count = 0;
}
// Tallenna mitatut arvot 5 arvon lähetyksiin
void save_measurement(float temperature, float humidity, float temperature2, measurement_t *measurements )
{
    if (MAX_MEASUREMENTS <= 0)
    {
        return;
    }

    int idx;
    if (measurement_count < MAX_MEASUREMENTS)
    {
        idx = measurement_count;
        measurement_count++;
        printf("kierros %d", measurement_count);
    }
    else
    {
        // Pudotetaan vanhin mittaus ja siirretään loput vasemmalle
        // memmove(kohde, lähde, tavumäärä) lähde = tästä indeksistä eteenpäin
        memmove(&measurements[0], &measurements[1], sizeof(measurement_t) * (MAX_MEASUREMENTS - 1));
        idx = MAX_MEASUREMENTS - 1;
    }

    measurements[idx].dht_temperature = temperature;
    measurements[idx].ds18b20_temperature = temperature2;
    measurements[idx].humidity = humidity;
    measurements[idx].timestamp = get_current_epoch_time();
}