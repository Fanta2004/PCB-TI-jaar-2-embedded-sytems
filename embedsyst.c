#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "pins_config.h"
#include "ir.h"
#include "remotes.h"
#include "sc9148_decode.h"
#include "rpl.h"
#include "oled.h"

#ifndef PICO_DEFAULT_LED_PIN
#define PICO_DEFAULT_LED_PIN 25
#endif

#define IR_DEBUG 1   // 1 = print ontvangen IR-codes in de seriele monitor (handig om toetsen te controleren)

// Menu toestanden
typedef enum {
    STATE_MENU_HOME,
    STATE_ENCODER,
    STATE_ADC,
    STATE_TIMER,
    STATE_WS2812B
} MenuState;

static MenuState current_menu = STATE_MENU_HOME;
static int selected_index = 0;
#define TOTAL_MENU_ITEMS 4

static bool oled_is_on = true;

// 1. Menu-encoder (pinnen uit pins_config.h). De draaiknop van rpl telt ook mee.
#define ENCODER_CLK MENU_ENCODER_CLK
#define ENCODER_DT  MENU_ENCODER_DT
#define ENCODER_SW  MENU_ENCODER_SW
static int encoder_count = 0;
static int last_encoder_clk = 1;
static int sw_low_count = 0;          // debounce: hoeveel loops de knop al laag is
#define SW_CONFIRM_LOOPS 4            // ~25 ms laag nodig voor een geldige druk
static int last_rpl_pos = 0;

// 2. ADC / Volume (komt van de rpl-potmeter)
static uint16_t adc_val = 0;
static uint8_t volume_pct = 0;

// 3. Timer
static uint32_t timer_seconds = 0;
static bool timer_running = false;
static uint32_t last_tick_time = 0;

// 4. Tweede WS2812B strip (menu-strip) die de rpl-LEDs spiegelt
#define WS2812_PIN      MENU_WS2812_PIN
#define MENU_LEDS_COUNT MENU_NUM_LEDS

static const uint16_t ws2812_instructions[] = {
    0x6221, 0x1123, 0x1400, 0x0400
};
static const struct pio_program ws2812_program = {
    .instructions = ws2812_instructions,
    .length = 4,
    .origin = -1,
};
static PIO ws2812_pio = pio1;
static uint ws2812_sm;

static void init_ws2812_hw(void) {
    ws2812_sm = pio_claim_unused_sm(ws2812_pio, true);
    uint offset = pio_add_program(ws2812_pio, &ws2812_program);
    pio_gpio_init(ws2812_pio, WS2812_PIN);
    pio_sm_set_consecutive_pindirs(ws2812_pio, ws2812_sm, WS2812_PIN, 1, true);

    pio_sm_config c = pio_get_default_sm_config();
    sm_config_set_wrap(&c, offset, offset + 3);
    sm_config_set_sideset_pins(&c, WS2812_PIN);
    sm_config_set_sideset(&c, 1, false, false);
    sm_config_set_out_shift(&c, false, true, 24);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);

    float div = clock_get_hz(clk_sys) / (800000.0f * 10.0f);
    sm_config_set_clkdiv(&c, div);

    pio_sm_init(ws2812_pio, ws2812_sm, offset, &c);
    pio_sm_set_enabled(ws2812_pio, ws2812_sm, true);
}

static inline void put_pixel_rgb(uint8_t r, uint8_t g, uint8_t b, int brightness) {
    uint8_t r_s = (r * brightness) / 100;
    uint8_t g_s = (g * brightness) / 100;
    uint8_t b_s = (b * brightness) / 100;
    uint32_t grb = ((uint32_t)g_s << 16) | ((uint32_t)r_s << 8) | (uint32_t)b_s;
    pio_sm_put_blocking(ws2812_pio, ws2812_sm, grb << 8u);
}

static void mirror_ws2812(int count, rpl_color_t color, int brightness) {
    uint8_t r = 0, g = 0, b = 0;
    if (color == RPL_COLOR_RED) r = 255;
    else if (color == RPL_COLOR_GREEN) g = 255;
    else if (color == RPL_COLOR_BLUE) b = 255;
    else if (color == RPL_COLOR_WHITE) { r = 255; g = 255; b = 255; }
    for (int i = 0; i < MENU_LEDS_COUNT; i++) {
        if (i < count) put_pixel_rgb(r, g, b, brightness);
        else           put_pixel_rgb(0, 0, 0, 0);
    }
}

// Houdt de menu-strip gelijk aan de rpl-strip
static void sync_menu_strip(void) {
    static int l_cnt = -1, l_col = -1, l_br = -1;
    int cnt = rpl_get_led_count();
    int col = (int)rpl_get_color();
    int br  = rpl_get_brightness();
    if (cnt != l_cnt || col != l_col || br != l_br) {
        mirror_ws2812(cnt, (rpl_color_t)col, br);
        l_cnt = cnt; l_col = col; l_br = br;
    }
}

static void enter_menu(int index) {
    selected_index = index;
    current_menu = (MenuState)(STATE_ENCODER + index);
}

void draw_menu(void) {
    if (!oled_is_on) return;

    // --- SCHERM 1: Hoofdmenu of actieve submenu ---
    oled_clear(1);
    if (current_menu == STATE_MENU_HOME) {
        oled_print_line(1, 0, "=== HOOFDMENU ===");
        static const char *menu_names[TOTAL_MENU_ITEMS] = {"1.Encoder", "2.ADC (Vol)", "3.Timer", "4.LEDs"};
        int first = (selected_index > 2) ? selected_index - 2 : 0;   // 3 regels zichtbaar
        for (int i = 0; i < 3; i++) {
            int idx = first + i;
            oled_printf_line(1, i + 1, "%s%s", (idx == selected_index) ? ">" : " ", menu_names[idx]);
        }
    } else if (current_menu == STATE_ENCODER) {
        oled_print_line(1, 0, "[ ROTARY ENCODER ]");
        oled_printf_line(1, 1, "Stand : %d", encoder_count);
        oled_print_line(1, 2, "Druk 'Terug' (<)");
        oled_print_line(1, 3, "voor hoofdmenu");
    } else if (current_menu == STATE_ADC) {
        oled_print_line(1, 0, "[ ADC / VOLUME ]");
        oled_printf_line(1, 1, "Raw   : %u", adc_val);
        oled_printf_line(1, 2, "Volume: %3u%%", volume_pct);
        oled_print_line(1, 3, "Druk 'Terug' (<)");
    } else if (current_menu == STATE_TIMER) {
        oled_print_line(1, 0, "[ TIMER SUBMENU ]");
        oled_printf_line(1, 1, "Tijd  : %02lu:%02lu", (unsigned long)(timer_seconds / 60), (unsigned long)(timer_seconds % 60));
        oled_print_line(1, 2, "OK = Start/Stop");
        oled_print_line(1, 3, "Terug = Hoofdmenu");
    } else if (current_menu == STATE_WS2812B) {
        oled_print_line(1, 0, "[ WS2812B LEDS ]");
        oled_printf_line(1, 1, "Kleur: %s", rpl_color_name(rpl_get_color()));
        oled_printf_line(1, 2, "LED:%d/%d Hel:%3d%%", rpl_get_led_count(), RPL_NUM_LEDS, rpl_get_brightness());
        oled_print_line(1, 3, "OK=Kleur Terug=<");
    }
    oled_update(1);

    // --- SCHERM 2: Systeem Status & Telemetrie ---
    oled_clear(2);
    oled_print_line(2, 0, "=SYSTEEM STATUS===");
    //oled_printf_line(2, 1, "Enc: %d | ADC: %u", encoder_count, adc_val);
    oled_printf_line(2, 2, "Tim:%lu", (unsigned long)timer_seconds);
    oled_printf_line(2, 2, "Vol: %3u%%", volume_pct);
    //oled_printf_line(2, 2, "Vol: %3u%% | Tim:%lu", volume_pct, (unsigned long)timer_seconds);
    oled_printf_line(2, 3, "LED:%s %d/%d", rpl_color_name(rpl_get_color()), rpl_get_led_count(), RPL_NUM_LEDS);
    oled_update(2);
}

// Voert een logische actie uit (afkomstig van een van de afstandsbedieningen)
static void handle_action(ir_action_t act) {
    if (act == IR_ACT_NONE) return;

    if (act == IR_ACT_POWER) {
        oled_is_on = !oled_is_on;
        if (oled_is_on) { oled_init(); draw_menu(); }
        else            { oled_power_off(); }
        return;
    }
    if (!oled_is_on) return;

    if (act >= IR_ACT_GOTO_1 && act <= IR_ACT_GOTO_4) {
        enter_menu(act - IR_ACT_GOTO_1);                      // directe sprong
    }
    else if (current_menu == STATE_MENU_HOME) {
        if (act == IR_ACT_NEXT) {
            selected_index = (selected_index + 1) % TOTAL_MENU_ITEMS;
        } else if (act == IR_ACT_PREV) {
            selected_index = (selected_index - 1 + TOTAL_MENU_ITEMS) % TOTAL_MENU_ITEMS;
        } else if (act == IR_ACT_OK) {
            enter_menu(selected_index);
        }
    }
    else {
        if (act == IR_ACT_BACK) {
            current_menu = STATE_MENU_HOME;
        } else if (current_menu == STATE_TIMER && act == IR_ACT_OK) {
            timer_running = !timer_running;
            last_tick_time = to_ms_since_boot(get_absolute_time());
        } else if (current_menu == STATE_WS2812B && (act == IR_ACT_OK || act == IR_ACT_NEXT)) {
            rpl_next_color();
        }
    }
    draw_menu();
}

int main() {
    stdio_init_all();
    sleep_ms(1500);

    printf("\r\n====================================================\r\n");
    printf("  Embedded Systems Main gestart (Dual OLED, rpl, 2 remotes)\r\n");
    printf("====================================================\r\n");

    rpl_init();

    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    gpio_put(PICO_DEFAULT_LED_PIN, 1);

    oled_init();
    oled_is_on = true;
    draw_menu();

    ir_init();

#if MENU_ENCODER_PRESENT
    gpio_init(ENCODER_CLK); gpio_set_dir(ENCODER_CLK, GPIO_IN); gpio_pull_up(ENCODER_CLK);
    gpio_init(ENCODER_DT);  gpio_set_dir(ENCODER_DT, GPIO_IN);  gpio_pull_up(ENCODER_DT);
    gpio_init(ENCODER_SW);  gpio_set_dir(ENCODER_SW, GPIO_IN);  gpio_pull_up(ENCODER_SW);
    last_encoder_clk = gpio_get(ENCODER_CLK);
#endif

    init_ws2812_hw();
    sync_menu_strip();

    uint32_t loop_counter = 0;

    while (true) {
        // rpl: encoder-draaiknop, knop en potmeter verwerken en LEDs aansturen
        rpl_update();
        sync_menu_strip();
        adc_val    = rpl_get_raw();
        volume_pct = (uint8_t)rpl_get_brightness();

        // Draaiknop van rpl telt ook mee in de Encoder-teller
        int rpos = rpl_get_position();
        if (rpos != last_rpl_pos) {
            encoder_count += rpos - last_rpl_pos;
            last_rpl_pos = rpos;
            draw_menu();
        }

#if MENU_ENCODER_PRESENT
        // --- Menu-encoder (pinnen 2, 3, 4) ---
        int curr_clk = gpio_get(ENCODER_CLK);
        if (last_encoder_clk == 0 && curr_clk == 1) {
            if (gpio_get(ENCODER_DT) == 1) {
                encoder_count++;
                if (current_menu == STATE_MENU_HOME) selected_index = (selected_index + 1) % TOTAL_MENU_ITEMS;
            } else {
                encoder_count--;
                if (current_menu == STATE_MENU_HOME) selected_index = (selected_index - 1 + TOTAL_MENU_ITEMS) % TOTAL_MENU_ITEMS;
            }
            draw_menu();
        }
        last_encoder_clk = curr_clk;

        // Drukknop: moet SW_CONFIRM_LOOPS achter elkaar laag zijn (korte storingspieken tellen niet)
        if (gpio_get(ENCODER_SW) == 0) {
            if (sw_low_count < 255) sw_low_count++;
            if (sw_low_count == SW_CONFIRM_LOOPS) {
                if (!oled_is_on) {
                    oled_is_on = true;
                    oled_init();
                    draw_menu();
                } else if (current_menu == STATE_MENU_HOME) {
                    enter_menu(selected_index);
                    draw_menu();
                } else {
                    current_menu = STATE_MENU_HOME;
                    draw_menu();
                }
            }
        } else {
            sw_low_count = 0;
        }
#endif

        // Timer bijhouden
        if (timer_running) {
            uint32_t now = to_ms_since_boot(get_absolute_time());
            if (now - last_tick_time >= 1000) {
                timer_seconds++;
                last_tick_time = now;
            }
        }

        // --- IR: remote 1 (NEC) ---
        uint32_t raw = 0;
        if (ir_poll_raw(&raw)) {
            uint16_t addr16 = 0;
            uint8_t cmd = 0;
            if (ir_decode_nec(raw, &addr16, &cmd)) {
                uint16_t key = (uint16_t)(((addr16 & 0xFF) << 8) | cmd);
                ir_action_t act = remotes_lookup_nec(key);
#if IR_DEBUG
                printf("IR NEC  code=0x%04X actie=%d\r\n", key, (int)act);
#endif
                handle_action(act);
            }
        }

        // --- IR: remote Martijn (SC9148B) ---
        uint16_t sc_word = 0;
        if (ir_poll_sc9148(&sc_word)) {
            ir_action_t act = remotes_lookup_sc9148(sc_word);
#if IR_DEBUG
            printf("IR SC9148 woord=0x%04X toets=%d actie=%d\r\n", sc_word, sc9148_key_number(sc_word), (int)act);
#endif
            handle_action(act);
        }

        // Scherm periodiek verversen (timer, ADC, status)
        if (oled_is_on) {
            loop_counter++;
            if (loop_counter % 50 == 0) draw_menu();
        }

        sleep_ms(5);   // klein houden (< 10 ms) zodat rpl geen draaistappen mist
    }

    return 0;
}
