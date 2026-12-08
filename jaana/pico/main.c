#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "hardware/clocks.h"
#include "hardware/vreg.h"

#include "measurements.h"
#include "json_pico.h"
#include "pico_wifi_scan.h"
#include "sensor_task.h"
#include "tls.h"
#include "ntp.h"
#include "onewire_library.h"
#include "aws_send.h"
#include "sensors_led.h"
#include "hardware/pwm.h"

#define MEASUREMENT_INTERVAL_MS 120000

void setup(void)
{
    stdio_init_all();
    sleep_ms(3000);

    gpio_init(DHT_PIN);
    gpio_set_dir(DHT_PIN, GPIO_IN);
    gpio_pull_up(DHT_PIN);

    gpio_init(DS18B20_PIN);
    gpio_set_dir(DS18B20_PIN, GPIO_IN);
    gpio_pull_up(DS18B20_PIN);

    gpio_init(LED_GREEN_PIN);
    gpio_set_dir(LED_GREEN_PIN, GPIO_OUT);

    gpio_init(LED_RED_PIN);
    gpio_set_dir(LED_RED_PIN, GPIO_OUT);

    gpio_set_function(RPWM, GPIO_FUNC_PWM);
    uint slice_num = pwm_gpio_to_slice_num(RPWM);

    pwm_set_wrap(slice_num, 65535);
    pwm_set_gpio_level(RPWM, 0);
    pwm_set_enabled(slice_num, true);
}

int main(void)
{
    setup();

    NTP_T *ntp_state = NULL;
    OW ow;

    if (!setup_onewire(&ow, pio0))
    {
        while (true)
        {
            sleep_ms(1000);
        } // Pysäytetään virhetilanteessa
    }

    init_cyw43_with_retry();

    // Wi-Fi-skannauksen ajastin
    wifi_scan_state_t scan_state = {.scan_started = false, .network_found = false, .scan_scheduled = false};

    async_at_time_worker_t scan_worker = {
        .do_work = scan_worker_fn,
        .user_data = &scan_state};
    hard_assert(async_context_add_at_time_worker_in_ms(cyw43_arch_async_context(), &scan_worker, 0));

    const char dht_id[] = "dht_JN";
    const char ds_id[] = "ds_1_JN";
    float temp = 0;

    // Ajastin anturimittauksille (ensimmäinen mittaus heti)
    absolute_time_t next_measurement_time = get_absolute_time();
    bool running = true;
    measurement_t measurements[MAX_MEASUREMENTS];

    while (running)
    {
        // 1. Pidä Wi-Fi-piiri ja taustatehtävät aktiivisina
        cyw43_arch_poll();

        // 2. Tarkista lopetuskomento
        int key = getchar_timeout_us(0);
        if (key == 'q' || key == 'Q')
        {
            running = false;
        }

        check_wifi_scan(&scan_state, &scan_worker, &ntp_state);

        // Anturimittaus 120 sekunnin välein ilman sleep
        if (get_current_epoch_time() > 0 && time_reached(next_measurement_time))
        {
       
            run_sensor_measurement_cycle(&ow, measurements);
            
            if (get_measurement_count() >= MAX_MEASUREMENTS)
            {
                cyw43_arch_poll();
                process_and_send_measurements(dht_id, ds_id, measurements);
            }

            next_measurement_time = make_timeout_time_ms(MEASUREMENT_INTERVAL_MS);
        }
        // jos ntp aikaa ei saada, niin tuuletus/ovenavaus toimii silti
        else if (time_reached(next_measurement_time))
        {
            // lue DS arvot
            if (DS18B20_read(&ow, &temp))
            {
                suorita_tehtava(temp);
            }
            next_measurement_time = make_timeout_time_ms(MEASUREMENT_INTERVAL_MS);
        }
        // Lyhyt lepo säästää virtaa, mutta ei haittaa Wi-Fi-pollausta
        sleep_ms(10);
    }

    // Siivotaan resurssit kun silmukasta poistutaan ('q')
    printf("Suljetaan järjestelmä...\n");
    ntp_deinit(ntp_state);
    async_context_remove_at_time_worker(cyw43_arch_async_context(), &scan_worker);
    cyw43_arch_disable_sta_mode();
    cyw43_arch_deinit();

    return 0;
}