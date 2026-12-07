#include "rotary.h"
#include "pins.h"
#include "pico/stdlib.h"

static int last_clk_state = 1;
static uint32_t last_event_time = 0;
static uint32_t last_btn_time = 0;

void rotary_init(void) {
    gpio_init(ENCODER_CLK);
    gpio_set_dir(ENCODER_CLK, GPIO_IN);
    gpio_pull_up(ENCODER_CLK);

    gpio_init(ENCODER_DT);
    gpio_set_dir(ENCODER_DT, GPIO_IN);
    gpio_pull_up(ENCODER_DT);

    gpio_init(ENCODER_SW);
    gpio_set_dir(ENCODER_SW, GPIO_IN);
    gpio_pull_up(ENCODER_SW);

    last_clk_state = gpio_get(ENCODER_CLK);
}

void rotary_process(int *led_count, int *color_mode) {
    int current_clk = gpio_get(ENCODER_CLK);
    int current_dt = gpio_get(ENCODER_DT);
    uint32_t now = time_us_32();

    // Controleer of de CLK-status is veranderd
    if (current_clk != last_clk_state) {
        // Korte debounce (3ms) zodat snelle richtingswisselingen direct worden opgepikt
        if (now - last_event_time > 3000) {
            // Als CLK omlaag gaat (falling edge), bepalen we de richting via DT
            if (current_clk == 0) {
                if (current_dt == 1) {
                    (*led_count)++; // De ene kant op
                } else {
                    (*led_count)--; // De andere kant op
                }
                
                // Beperk tussen 0 en 8 LEDs
                if (*led_count > NUM_LEDS) *led_count = NUM_LEDS;
                if (*led_count < 0) *led_count = 0;
            }
            last_event_time = now;
        }
        last_clk_state = current_clk;
    }

    // 2. Drukknop (SW) verwerken met 200ms debounce
    if (gpio_get(ENCODER_SW) == 0) {
        if (now - last_btn_time > 200000) {
            (*color_mode)++;
            if (*color_mode > 4) {
                *color_mode = 0; // Terug naar Alles Uit / begin
            }
            last_btn_time = now;
        }
    }
}