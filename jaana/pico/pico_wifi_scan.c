/**
 * Alkuperäinen toteutus perustuu Raspberry Pi (Trading) Ltd:n
 * tarjoamaan picow wifi scan -esimerkkikoodiin.
 *
 * Lähde: Raspberry Pi Pico SDK -esimerkkikoodi
 * Copyright (c) 2022 Raspberry Pi (Trading) Ltd.
 *
 * Koodia on muokattu ja täydennetty tämän projektin tarpeisiin.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

#include <string.h>
#include "pico_wifi_scan.h"
#include "ntp.h"
#include <stdbool.h>

#define WIFI_SCAN_INTERVAL_MS 10 * 1000U
#define CYW43_INIT_MAX_RETRIES 5U
#define CYW43_INIT_RETRY_DELAY_MS 1000U

bool wifi_connection_ok(void)
{
    return cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA) == CYW43_LINK_UP;
}

static void schedule_scan(async_context_t *ctx, wifi_scan_state_t *state, async_at_time_worker_t *worker, uint32_t delay_ms)
{
    async_context_remove_at_time_worker(ctx, worker);
    async_context_add_at_time_worker_in_ms(ctx, worker, delay_ms);
    if (state)
    {
        state->scan_scheduled = true;
    }
}

static int scan_result(void *env, const cyw43_ev_scan_result_t *result)
{
    if (result)
    {
        wifi_scan_state_t *state = (wifi_scan_state_t *)env;

        // Tarkistetaan vastaako löydetty verkko omaa verkkoa
        if (strncmp((const char *)result->ssid, TARGET_SSID, result->ssid_len) == 0 &&
            strlen(TARGET_SSID) == result->ssid_len)
        {
            printf("Haluttu verkko löydetty.\n");
            state->network_found = true;
            // Palauttamalla muun kuin 0, CYW43-ajuri lopettaa meneillään olevan skannauksen heti
            return 1;
        }
    }
    return 0;
}

// Etsitään määritelty verkko
void scan_worker_fn(async_context_t *context, async_at_time_worker_t *worker)
{
    (void)context;
    wifi_scan_state_t *state = (wifi_scan_state_t *)worker->user_data;
    if (!state)
        return;

    state->scan_scheduled = false;

    if (wifi_connection_ok())
        return;

    state->network_found = false;
    cyw43_wifi_scan_options_t scan_options = {0};
    int err = cyw43_wifi_scan(&cyw43_state, &scan_options, state, scan_result);
    if (err == 0)
    {
        state->scan_started = true;
        printf("Suoritetaan Wi-Fi-skannaus...\n");
    }
    else
    {
        printf("Skannauksen aloitus epäonnistui: %d\n", err);
        schedule_scan(cyw43_arch_async_context(), state, worker, WIFI_SCAN_INTERVAL_MS);
    }
}
// tarkistaa wifiyhteyden ja NTP ajastimen ja tarvittaessa tehdään uudelleen käynnistys
void check_wifi_scan(wifi_scan_state_t *scan_state, async_at_time_worker_t *scan_worker, NTP_T **ntp_state)
{
    if (!scan_state || !scan_worker || !ntp_state)
    {
        printf("Ei tarvittavia skannaustietoja.\n");
        return;
    }

    // Varmistetaan vain NTP-ajastimen käynnistys
    if (wifi_connection_ok())
    {
        scan_state->scan_started = false;
        scan_state->network_found = false;
        scan_state->scan_scheduled = false;

        if (*ntp_state == NULL)
        {
            *ntp_state = ntp_init();
            if (*ntp_state != NULL)
            {
                printf("ntp intit suoritettu.\n");
                ntp_start(*ntp_state);
            }
        }
        return;
    }

    // Skannaus kesken -> odotetaan valmistumista
    if (cyw43_wifi_scan_active(&cyw43_state))
    {
        return;
    }

    // Skannaus päättynyt
    if (scan_state->scan_started)
    {
        scan_state->scan_started = false;

        if (scan_state->network_found)
        {
            printf("Yhdistetään verkkoon...\n");
            int status = cyw43_arch_wifi_connect_timeout_ms(
                TARGET_SSID, TARGET_PASSWORD, CYW43_AUTH_WPA2_AES_PSK, 30000);

            if (status == 0)
            {
                printf("Yhdistetty Wi-Fi-verkkoon!\n");
                scan_state->network_found = false;
                return;
            }

            printf("Yhdistäminen epäonnistui (%d).\n", status);
            scan_state->network_found = false;
            cyw43_wifi_leave(&cyw43_state, CYW43_ITF_STA);
        }
        else
        {
            printf("Verkkoa ei löytynyt.\n");
        }

        schedule_scan(cyw43_arch_async_context(), scan_state, scan_worker, WIFI_SCAN_INTERVAL_MS);
        return;
    }
    // Varmista skannauksen uudelleenajastus:
    // Jos !wifi_connection_ok() eikä skannaus ole käynnissä (!cyw43_wifi_scan_active(&cyw43_state)),
    // varmista että scan_worker on ajastettu (esim. oma lippu scan_scheduled tai ajastuksen varmistus,
    // ettei se jää vahingossa ajastamatta).
    if (!wifi_connection_ok() && !cyw43_wifi_scan_active(&cyw43_state) && !scan_state->scan_scheduled)
    {
        schedule_scan(cyw43_arch_async_context(), scan_state, scan_worker, WIFI_SCAN_INTERVAL_MS);
    }
}

// Cyw43 piirin alustus ja station mode käyttöönotto
bool init_cyw43_with_retry(void)
{
    for (uint attempt = 1U; attempt <= CYW43_INIT_MAX_RETRIES; ++attempt)
    {
        int err = cyw43_arch_init();
        if (err == 0)
        {
            cyw43_arch_enable_sta_mode();
            printf("CYW43 alustettu onnistuneesti (yritys %u/%u)\n",
                   attempt, CYW43_INIT_MAX_RETRIES);
            return true;
        }

        printf("CYW43-alustus epäonnistui (yritys %u/%u, virhe %d)\n",
               attempt, CYW43_INIT_MAX_RETRIES, err);

        // Pura mahdollinen osittain alustettu tila ennen uutta yritystä
        cyw43_arch_deinit();

        if (attempt < CYW43_INIT_MAX_RETRIES)
        {
            sleep_ms(CYW43_INIT_RETRY_DELAY_MS);
        }
    }

    printf("CYW43-alustus epäonnistui kaikkien %u yrityksen jälkeen\n",
           CYW43_INIT_MAX_RETRIES);
    return false;
}