#include "leds.h"
#include "pins.h"
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"

static const uint16_t ws2812_instructions[] = {
    0x6221, 0x1123, 0x1400, 0x0400
};

static const struct pio_program ws2812_program = {
    .instructions = ws2812_instructions,
    .length = 4,
    .origin = -1,
};

static PIO pio = pio1;   // pio0 is voor de IR-ontvanger
static uint sm;

void leds_init(void) {
    sm = pio_claim_unused_sm(pio, true);
    uint offset = pio_add_program(pio, &ws2812_program);
    pio_gpio_init(pio, WS2812_PIN);
    pio_sm_set_consecutive_pindirs(pio, sm, WS2812_PIN, 1, true);

    pio_sm_config c = pio_get_default_sm_config();
    sm_config_set_wrap(&c, offset, offset + 3);
    sm_config_set_sideset_pins(&c, WS2812_PIN);
    sm_config_set_sideset(&c, 1, false, false);
    sm_config_set_out_shift(&c, false, true, 24);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);

    float div = clock_get_hz(clk_sys) / (800000.0f * 10.0f);
    sm_config_set_clkdiv(&c, div);

    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);
}

static inline uint32_t urgb_u32(uint8_t r, uint8_t g, uint8_t b, int brightness) {
    uint8_t r_scaled = (r * brightness) / 100;
    uint8_t g_scaled = (g * brightness) / 100;
    uint8_t b_scaled = (b * brightness) / 100;

    return ((uint32_t)(g_scaled) << 16) | ((uint32_t)(r_scaled) << 8) | (uint32_t)(b_scaled);
}

static inline void put_pixel(uint32_t pixel_grb) {
    pio_sm_put_blocking(pio, sm, pixel_grb << 8u);
}

void update_leds(int active_count, int color_mode, int brightness_percent) {
    uint8_t r = 0, g = 0, b = 0;

    if (color_mode == 1) { r = 255; }
    else if (color_mode == 2) { g = 255; }
    else if (color_mode == 3) { b = 255; }
    else if (color_mode == 4) { r = 255; g = 255; b = 255; }
    else { r = 0; g = 0; b = 0; }

    uint32_t active_color = urgb_u32(r, g, b, brightness_percent);
    uint32_t off_color = urgb_u32(0, 0, 0, brightness_percent);

    for (int i = 0; i < NUM_LEDS; i++) {
        if (i < active_count) {
            put_pixel(active_color);
        } else {
            put_pixel(off_color);
        }
    }
}