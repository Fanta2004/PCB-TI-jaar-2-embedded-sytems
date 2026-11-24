#include <stdio.h>
#include "pico/stdlib.h"
#include "led-disp.h"
#include "led-strip.h"
#include "led-strip.pio.h"


int main()
{
    stdio_init_all();
    led_disp_init();
    led_strip_init();

    while (1) {
        led_disp_clear(&oled1);
        led_disp_draw_text(&oled1, 0, 0, "wazzahhh", 1);
        led_disp_show(&oled1);

        led_disp_clear(&oled2);
        led_disp_draw_text(&oled2, 0, 0, "hoppaaaa", 2);
        led_disp_show(&oled2);

        sleep_ms(1000);
    
        static rgb_t leds[NUM_LEDS];

        const uint8_t L = 32;
        const rgb_t colors[] = {
            {L, 0, 0},   // rood
            {0, L, 0},   // groen
            {0, 0, L},   // blauw
            {L, L, 0},   // geel
            {0, L, L},   // cyaan
            {L, 0, L},   // magenta
            {L, L, L},   // wit
            {0, 0, 0},   // uit
        };
        const char *names[] = {"rood", "groen", "blauw", "geel", "cyaan", "magenta", "wit", "uit"};

        for (size_t c = 0; c < sizeof(colors) / sizeof(colors[0]); c++) {
            ws_fill(leds, NUM_LEDS, colors[c]);
            ws_show(leds, NUM_LEDS);
            printf("Kleur: %s\n", names[c]);
            sleep_ms(1000);
        }
        
    }

        
}