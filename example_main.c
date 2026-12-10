/**
 * example_main.c  -  Minimaal voorbeeld van het gebruik van de rpl-library.
 * Dit is NIET onderdeel van de library, alleen een voorbeeld om te kopiëren.
 */
#include <stdio.h>
#include "pico/stdlib.h"
#include "rpl.h"

int main(void) {
    stdio_init_all();
    sleep_ms(1500);                 /* tijd om de seriële monitor te openen */

    rpl_init();                     /* 1. eenmalig starten */

    while (true) {
        if (rpl_update()) {         /* 2. elke ronde aanroepen; true = er is iets veranderd */
            printf("LEDs: %d/%d | kleur: %s | helderheid: %d%% | positie: %d\n",
                   rpl_get_led_count(), RPL_NUM_LEDS,
                   rpl_color_name(rpl_get_color()),
                   rpl_get_brightness(),
                   rpl_get_position());
        }

        /* ... hier komt je eigen code: scherm, IR, enzovoort ... */

        sleep_ms(5);                /* houd dit klein (< 10 ms) zodat je geen draaistappen mist */
    }
}
