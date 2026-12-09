#include "json_pico.h"
#include "measurements.h"
#include "ntp.h"
#include "sensors_led.h"
#include "aws_send.h"
#include "aws_certs.h"
#include "tls.h"
#include "signal.h"
#include "pico_wifi_scan.h"

// Jsonin muodostus ja sen lähettäminen AWS
void process_and_send_measurements(const char *dht_id, const char *ds_id, measurement_t *measurements)
{
    (void)ds_id;
    int count = get_measurement_count();

    // Staattinen puskuri säästää pino-muistia (stack)
    static char json_buffer[1024];

    if (get_current_epoch_time() <= 0 || !wifi_connection_ok())
    {
        printf("Lähetystä ei voida suorittaa: NTP-aika puuttuu tai Wi-Fi ei ole yhdistetty\n");
        return;
    }

    int json_len = create_json_dht(json_buffer, sizeof(json_buffer), dht_id, measurements);
    if (json_len < 0)
    {
        printf("Virhe DHT22 JSON-muodostuksessa (puskuri täynnä tai virhe).\n");
        return;
    }

    printf("%s\n", json_buffer);

    printf("Lähetetään DHT22 JSON AWS:ään...\n");

    if (send_http_post(json_buffer))
    {
        printf("Lähetys AWS:ään onnistui!\n");
        blink(LED_GREEN_PIN);
        blink(LED_GREEN_PIN);
        reset_measurement_count();
    }
    else
    {
        printf("Lähetys epäonnistui – säilytetään mittaukset seuraavaa yritystä varten.\n");
    }
}
