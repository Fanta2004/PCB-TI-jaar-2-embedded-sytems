#include <stdio.h>
#include "pico/stdlib.h"
#include "led-disp.h"


int main()
{
    stdio_init_all();
    led_disp_init();

    while (1) {
        led_disp_clear(&oled1);
        led_disp_draw_text(&oled1, 0, 0, "wazzahhh", 1);
        led_disp_show(&oled1);

        led_disp_clear(&oled2);
        led_disp_draw_text(&oled2, 0, 0, "hoppaaaa", 2);
        led_disp_show(&oled2);

        sleep_ms(1000);
    }
    
}
