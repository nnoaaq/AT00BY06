#include "sensors_led.h"
#include <stdio.h>
#include "pico/stdlib.h"

void blink(int pin)
{
    // AWS-lähetyksen onnistumisen merkkivalo
    if (pin == LED_GREEN_PIN)
    {
        sleep_ms(50);
        gpio_put(LED_GREEN_PIN, 1);
        sleep_ms(100);
        gpio_put(LED_GREEN_PIN, 0);
    }
    // kriittisen lämpötilan ylittymisen tai alittumisen merkkivalo
    if (pin == LED_RED_PIN)
    {
        sleep_ms(50);
        gpio_put(LED_RED_PIN, 1);
        sleep_ms(100);
        gpio_put(LED_RED_PIN, 0);
        sleep_ms(100);
        gpio_put(LED_RED_PIN, 1);
        sleep_ms(100);
        gpio_put(LED_RED_PIN, 0);
    }
}