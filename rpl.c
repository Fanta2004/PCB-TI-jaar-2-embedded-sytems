/**
 * rpl.c  -  Implementatie van de "Rotary + Potmeter + LEDs" library.
 * Zie rpl.h voor uitleg over het gebruik. Hier hoef je normaal niets aan te passen.
 */
#include "rpl.h"

#include <stdio.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"

/* Controle: potmeter moet op een ADC-pin zitten (GPIO 26, 27 of 28). */
#if (RPL_PIN_POT < 26) || (RPL_PIN_POT > 28)
#error "RPL_PIN_POT moet GPIO 26, 27 of 28 zijn (ADC0, ADC1 of ADC2)"
#endif
#define RPL_ADC_CHANNEL (RPL_PIN_POT - 26)

/* ================================================================== */
/*  Interne toestand                                                  */
/* ================================================================== */
static int         s_led_count  = RPL_START_LED_COUNT;
static rpl_color_t s_color      = (rpl_color_t)RPL_START_COLOR;
static int         s_brightness = 0;        /* 0-100 % */
static uint16_t    s_raw        = 0;        /* gefilterde ADC-waarde */
static int         s_position   = 0;        /* encoder-teller (onbegrensd) */
static bool        s_button_flag = false;   /* wordt true bij een knopdruk */

/* ================================================================== */
/*  WS2812B (via PIO)                                                 */
/* ================================================================== */

/* Standaard WS2812-programma (zelfde als pico-examples), 4 instructies:
 *   out x, 1      side 0 [2]
 *   jmp !x, 3     side 1 [1]
 *   jmp 0         side 1 [4]
 *   jmp 0         side 0 [4]
 * Eén bit duurt 10 PIO-klokcycli; klok wordt ingesteld op 800 kHz * 10. */
static const uint16_t ws2812_instructions[] = { 0x6221, 0x1123, 0x1400, 0x0400 };
static const struct pio_program ws2812_program = {
    .instructions = ws2812_instructions,
    .length = 4,
    .origin = -1,
};

static PIO  s_pio = RPL_PIO;
static uint s_sm;

static void ws2812_init(void) {
    s_sm = pio_claim_unused_sm(s_pio, true);
    uint offset = pio_add_program(s_pio, &ws2812_program);

    pio_gpio_init(s_pio, RPL_PIN_WS2812);
    pio_sm_set_consecutive_pindirs(s_pio, s_sm, RPL_PIN_WS2812, 1, true);

    pio_sm_config c = pio_get_default_sm_config();
    sm_config_set_wrap(&c, offset, offset + 3);
    sm_config_set_sideset_pins(&c, RPL_PIN_WS2812);
    sm_config_set_sideset(&c, 1, false, false);
    sm_config_set_out_shift(&c, false, true, 24);      /* MSB eerst, autopull na 24 bits */
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);
    sm_config_set_clkdiv(&c, clock_get_hz(clk_sys) / (800000.0f * 10.0f));

    pio_sm_init(s_pio, s_sm, offset, &c);
    pio_sm_set_enabled(s_pio, s_sm, true);
}

/* Maakt een GRB-pixel (WS2812 verwacht groen, rood, blauw) met helderheid in %. */
static inline uint32_t make_pixel(uint8_t r, uint8_t g, uint8_t b, int brightness) {
    uint32_t rs = (r * brightness) / 100;
    uint32_t gs = (g * brightness) / 100;
    uint32_t bs = (b * brightness) / 100;
    return (gs << 16) | (rs << 8) | bs;
}

static inline void put_pixel(uint32_t grb) {
    pio_sm_put_blocking(s_pio, s_sm, grb << 8u);
}

static void leds_show(void) {
    uint8_t r = 0, g = 0, b = 0;
    switch (s_color) {
        case RPL_COLOR_RED:   r = 255; break;
        case RPL_COLOR_GREEN: g = 255; break;
        case RPL_COLOR_BLUE:  b = 255; break;
        case RPL_COLOR_WHITE: r = g = b = 255; break;
        default: break;                                  /* uit */
    }
    uint32_t on = make_pixel(r, g, b, s_brightness);
    for (int i = 0; i < RPL_NUM_LEDS; i++) {
        put_pixel(i < s_led_count ? on : 0);
    }
}

/* ================================================================== */
/*  Rotary encoder + knop                                             */
/* ================================================================== */
static int      s_last_clk = 1;
static uint32_t s_last_enc_time = 0;
static int      s_last_sw = 1;
static uint32_t s_last_btn_time = 0;

static void gpio_input_pullup(uint pin) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    gpio_pull_up(pin);
}

static void rotary_init(void) {
    gpio_input_pullup(RPL_PIN_ENCODER_CLK);
    gpio_input_pullup(RPL_PIN_ENCODER_DT);
    gpio_input_pullup(RPL_PIN_ENCODER_SW);
    s_last_clk = gpio_get(RPL_PIN_ENCODER_CLK);
    s_last_sw  = gpio_get(RPL_PIN_ENCODER_SW);
}

static int clamp_leds(int n) {
    if (n < 0) return 0;
    if (n > RPL_NUM_LEDS) return RPL_NUM_LEDS;
    return n;
}

/* @return true als er iets veranderde */
static bool rotary_process(void) {
    bool changed = false;
    uint32_t now = time_us_32();

    /* --- Draaien: op de dalende flank van CLK bepaalt DT de richting --- */
    int clk = gpio_get(RPL_PIN_ENCODER_CLK);
    if (clk != s_last_clk) {
        if ((now - s_last_enc_time) > RPL_ENCODER_DEBOUNCE_US) {
            if (clk == 0) {
                int step = gpio_get(RPL_PIN_ENCODER_DT) ? +1 : -1;
                s_position += step;
                s_led_count = clamp_leds(s_led_count + step);
                changed = true;
            }
            s_last_enc_time = now;
        }
        s_last_clk = clk;
    }

    /* --- Knop: één actie per druk (dalende flank), met debounce --- */
    int sw = gpio_get(RPL_PIN_ENCODER_SW);
    if (s_last_sw == 1 && sw == 0 && (now - s_last_btn_time) > RPL_BUTTON_DEBOUNCE_US) {
        s_last_btn_time = now;
        s_button_flag = true;
#if RPL_BUTTON_CYCLES_COLOR
        rpl_next_color();
        changed = true;
#endif
    }
    s_last_sw = sw;

    return changed;
}

/* ================================================================== */
/*  Potmeter                                                          */
/* ================================================================== */

/* Lookup-table voor een soepele (niet-lineaire) helderheidsregeling.
 * Index 0-99 -> waarde 0-4095. */
static const uint16_t pot_log_lut[100] = {
       0,    0,    1,    3,    6,   10,   15,   20,
      26,   33,   41,   50,   60,   70,   81,   94,
     106,  120,  135,  150,  167,  184,  202,  221,
     240,  261,  282,  304,  327,  351,  376,  401,
     427,  455,  482,  511,  541,  571,  603,  635,
     668,  702,  737,  772,  808,  846,  884,  922,
     962, 1003, 1044, 1086, 1129, 1173, 1218, 1263,
    1310, 1357, 1405, 1454, 1504, 1554, 1606, 1658,
    1711, 1765, 1820, 1875, 1931, 1989, 2047, 2106,
    2165, 2226, 2287, 2350, 2413, 2477, 2541, 2607,
    2674, 2741, 2809, 2878, 2948, 3018, 3090, 3162,
    3235, 3309, 3384, 3459, 3536, 3613, 3691, 3770,
    3850, 3931, 4012, 4095
};

static uint32_t s_last_pot_ms = 0;
static bool     s_pot_first = true;

static void pot_init(void) {
    adc_init();
    adc_gpio_init(RPL_PIN_POT);
    adc_select_input(RPL_ADC_CHANNEL);
}

static uint16_t pot_read_averaged(void) {
    adc_select_input(RPL_ADC_CHANNEL);   /* voor het geval andere code een ander kanaal koos */
    uint32_t sum = 0;
    for (int i = 0; i < RPL_POT_SAMPLES; i++) {
        sum += adc_read();
        sleep_us(100);
    }
    return (uint16_t)(sum / RPL_POT_SAMPLES);
}

/* @return true als de helderheid veranderde */
static bool pot_process(void) {
    uint32_t now_ms = to_ms_since_boot(get_absolute_time());
    if (!s_pot_first && (now_ms - s_last_pot_ms) < RPL_POT_INTERVAL_MS) return false;
    s_last_pot_ms = now_ms;
    s_pot_first = false;

    uint16_t raw = pot_read_averaged();

    /* Deadzone: kleine ruis negeren. Aan de uiteinden altijd bijwerken, anders blijft de
     * waarde tot (deadzone-1) stappen voor het einde hangen en haal je nooit 0 % / 100 %. */
    if (abs((int)raw - (int)s_raw) >= RPL_POT_DEADZONE ||
        raw >= RPL_POT_RAW_MAX || raw <= RPL_POT_RAW_MIN) {
        s_raw = raw;
    }

    /* Schaal het bereik dat de potmeter echt haalt (bv. 0..4085) naar 0..4095 */
    int scaled = ((int)s_raw - RPL_POT_RAW_MIN) * 4095 / (RPL_POT_RAW_MAX - RPL_POT_RAW_MIN);
    if (scaled < 0) scaled = 0;
    if (scaled > 4095) scaled = 4095;

    int index = (scaled * 99 + 2047) / 4095;          /* afronden i.p.v. afkappen */
    if (index > 99) index = 99;
    int pct = (pot_log_lut[index] * 100 + 2047) / 4095;
    if (pct > 100) pct = 100;

    bool changed = (pct != s_brightness);
    s_brightness = pct;
    return changed;
}

/* ================================================================== */
/*  Publieke functies                                                 */
/* ================================================================== */

void rpl_init(void) {
    ws2812_init();
    rotary_init();
    pot_init();
    pot_process();   /* eerste meting, zodat de helderheid meteen klopt */
    leds_show();
}

bool rpl_update(void) {
    bool changed = false;
    changed |= rotary_process();
    changed |= pot_process();

    static bool first = true;
    if (changed || first) {
        first = false;
        leds_show();
#if RPL_DEBUG
        printf("[RPL] LEDs:%d kleur:%s helderheid:%d%% positie:%d\n",
               s_led_count, rpl_color_name(s_color), s_brightness, s_position);
#endif
    }
    return changed;
}

int         rpl_get_led_count(void)  { return s_led_count; }
rpl_color_t rpl_get_color(void)      { return s_color; }
int         rpl_get_brightness(void) { return s_brightness; }
uint16_t    rpl_get_raw(void)        { return s_raw; }
int         rpl_get_position(void)   { return s_position; }
void        rpl_reset_position(void) { s_position = 0; }

const char *rpl_color_name(rpl_color_t color) {
    static const char *const names[RPL_COLOR_COUNT] = { "UIT", "ROOD", "GROEN", "BLAUW", "WIT" };
    return ((unsigned)color < RPL_COLOR_COUNT) ? names[color] : "?";
}

void rpl_set_led_count(int count) {
    s_led_count = clamp_leds(count);
    leds_show();
}

void rpl_set_color(rpl_color_t color) {
    if ((unsigned)color >= RPL_COLOR_COUNT) return;
    s_color = color;
    leds_show();
}

void rpl_next_color(void) {
    rpl_set_color((rpl_color_t)((s_color + 1) % RPL_COLOR_COUNT));
}

bool rpl_button_pressed(void) {
    bool f = s_button_flag;
    s_button_flag = false;
    return f;
}
