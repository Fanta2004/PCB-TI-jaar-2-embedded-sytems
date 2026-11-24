#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "led-strip.h"
#include "led-strip.pio.h"

static PIO pio = pio0;
static int sm;

int led_strip_init(void) {
    uint offset = pio_add_program(pio, &led_strip_program);
    sm = pio_claim_unused_sm(pio, true);

    pio_gpio_init(pio, WS_PIN);
    pio_sm_set_consecutive_pindirs(pio, sm, WS_PIN, 1, true);

    pio_sm_config c = led_strip_program_get_default_config(offset);
    sm_config_set_sideset_pins(&c, WS_PIN);
    sm_config_set_out_shift(&c, false, true, 24);       // MSB eerst, autopull 24 bit
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    sm_config_set_clkdiv(&c, clock_get_hz(clk_sys) / (800000.0f * 10)); // 10 cycles/bit

    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);
    return 0;
}

void ws_show(const rgb_t *leds, size_t n) {
    for (size_t i = 0; i < n; i++) {
        uint32_t grb = ((uint32_t)leds[i].g << 24) | ((uint32_t)leds[i].r << 16) | ((uint32_t)leds[i].b << 8);
        pio_sm_put_blocking(pio, sm, grb);
    }
    sleep_us(RESET_US);
}

void ws_fill(rgb_t *leds, size_t n, rgb_t color) {
    for (size_t i = 0; i < n; i++) {
        leds[i] = color;
    }
}