#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "pins_config.h"
#include "ir.h"
#include "remotes.h"
#include "rotary_pot_logic.h"

#include "oled.h"

#ifndef PICO_DEFAULT_LED_PIN
#define PICO_DEFAULT_LED_PIN 25
#endif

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

// Subsystem variabelen & staten
// 1. Encoder (pinnen komen uit pins_config.h)
#define ENCODER_CLK MENU_ENCODER_CLK
#define ENCODER_DT  MENU_ENCODER_DT
#define ENCODER_SW  MENU_ENCODER_SW
static int encoder_count = 0;
static int last_encoder_clk = 1;
static int last_encoder_sw = 1;

// 2. ADC / Volume (komt van de potmeter-module)
static uint16_t adc_val = 0;
static uint8_t volume_pct = 0;

// 3. Timer
static uint32_t timer_seconds = 0;
static bool timer_running = false;
static uint32_t last_tick_time = 0;

// 4. WS2812B LEDS (pin uit pins_config.h)
#define WS2812_PIN         MENU_WS2812_PIN
#define MENU_LEDS_COUNT    MENU_NUM_LEDS
static int led_color_mode = 0; 

// PIO programma voor WS2812B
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

static inline void put_pixel_rgb(uint8_t r, uint8_t g, uint8_t b) {
    uint8_t r_s = (r * MENU_BRIGHTNESS_PERCENT) / 100;
    uint8_t g_s = (g * MENU_BRIGHTNESS_PERCENT) / 100;
    uint8_t b_s = (b * MENU_BRIGHTNESS_PERCENT) / 100;
    uint32_t grb = ((uint32_t)g_s << 16) | ((uint32_t)r_s << 8) | (uint32_t)b_s;
    pio_sm_put_blocking(ws2812_pio, ws2812_sm, grb << 8u);
}

static void set_ws2812_color(int mode) {
    uint8_t r = 0, g = 0, b = 0;
    if (mode == 1) r = 255;
    else if (mode == 2) g = 255;
    else if (mode == 3) b = 255;
    else if (mode == 4) { r = 255; g = 255; b = 255; }

    for (int i = 0; i < MENU_LEDS_COUNT; i++) {
        put_pixel_rgb(r, g, b);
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
        const char *color_names[] = {"UIT", "ROOD", "GROEN", "BLAUW", "WIT"};
        oled_printf_line(1, 1, "Kleur : %s", color_names[led_color_mode]);
        oled_print_line(1, 2, "OK = Wissel Kleur");
        oled_print_line(1, 3, "Terug = Hoofdmenu");
    }
    oled_update(1);

    // --- SCHERM 2: Systeem Status & Telemetrie ---
    oled_clear(2);
    oled_print_line(2, 0, "=== SYSTEEM STATUS ===");
    oled_printf_line(2, 1, "Enc: %d | ADC: %u", encoder_count, adc_val);
    oled_printf_line(2, 2, "Vol: %3u%% | Tim:%lu", volume_pct, (unsigned long)timer_seconds);
    const char *color_names_s2[] = {"UIT", "ROOD", "GROEN", "BLAUW", "WIT"};
    oled_printf_line(2, 3, "LED: %s", color_names_s2[led_color_mode]);
    oled_update(2);
}

int main() {
    stdio_init_all();
    sleep_ms(1500);

    printf("\r\n====================================================\r\n");
    printf("  Embedded Systems Main gestart (Dual OLED & PIO1)\r\n");
    printf("====================================================\r\n");

    //rotary-pot-led
    rotary_pot_init();

    // On-board LED init
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    gpio_put(PICO_DEFAULT_LED_PIN, 1);

    // OLED & IR init
    oled_init();
    oled_is_on = true; 
    draw_menu();

    ir_init();
    
    // Encoder pins init
    gpio_init(ENCODER_CLK); gpio_set_dir(ENCODER_CLK, GPIO_IN); gpio_pull_up(ENCODER_CLK);
    gpio_init(ENCODER_DT);  gpio_set_dir(ENCODER_DT, GPIO_IN);  gpio_pull_up(ENCODER_DT);
    gpio_init(ENCODER_SW);  gpio_set_dir(ENCODER_SW, GPIO_IN);  gpio_pull_up(ENCODER_SW);
    last_encoder_clk = gpio_get(ENCODER_CLK);
    last_encoder_sw  = gpio_get(ENCODER_SW);

    // WS2812 init (op PIO1)
    init_ws2812_hw();
    set_ws2812_color(0);

    uint32_t loop_counter = 0;

    while (true) {
        // ADC-waarden komen van de potmeter-module (wordt onderaan de loop ververst)
        adc_val    = rotary_pot_get_raw();
        volume_pct = (uint8_t)rotary_pot_get_brightness();

        // --- 1. ACHTERGROND / SENSORS POLLEN ---
        int curr_clk = gpio_get(ENCODER_CLK);
        if (last_encoder_clk == 0 && curr_clk == 1) {
            if (gpio_get(ENCODER_DT) == 1) {
                encoder_count++;
                if (current_menu == STATE_MENU_HOME) {
                    selected_index = (selected_index + 1) % TOTAL_MENU_ITEMS;
                }
                draw_menu();
            } else {
                encoder_count--;
                if (current_menu == STATE_MENU_HOME) {
                    selected_index = (selected_index - 1 + TOTAL_MENU_ITEMS) % TOTAL_MENU_ITEMS;
                }
                draw_menu();
            }
        }
        last_encoder_clk = curr_clk;

        int curr_sw = gpio_get(ENCODER_SW);
        if (last_encoder_sw == 1 && curr_sw == 0) {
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
        last_encoder_sw = curr_sw;

        // Timer bijhouden
        if (timer_running) {
            uint32_t now = to_ms_since_boot(get_absolute_time());
            if (now - last_tick_time >= 1000) {
                timer_seconds++;
                last_tick_time = now;
            }
        }

        // --- 2. IR AFSTANDSBEDIENING VERWERKEN ---
        uint16_t addr16 = 0;
        uint8_t cmd = 0;
        if (ir_poll_command_16bit(&addr16, &cmd)) {
            uint16_t unique_key = ((addr16 & 0xFF) << 8) | cmd;
            ir_action_t act = remotes_lookup(unique_key);

            if (act == IR_ACT_NONE) {
                printf("IR: onbekende code 0x%04X\r\n", unique_key);
            }
            else if (act == IR_ACT_POWER) {
                oled_is_on = !oled_is_on;
                if (oled_is_on) {
                    oled_init();
                    draw_menu();
                } else {
                    oled_power_off();
                }
            }
            else if (oled_is_on) {
                if (act >= IR_ACT_GOTO_1 && act <= IR_ACT_GOTO_4) {
                    enter_menu(act - IR_ACT_GOTO_1);          // directe sprong (INPUT 1-4)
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
                    }
                    else if (current_menu == STATE_TIMER && act == IR_ACT_OK) {
                        timer_running = !timer_running;
                        last_tick_time = to_ms_since_boot(get_absolute_time());
                    }
                    else if (current_menu == STATE_WS2812B && (act == IR_ACT_OK || act == IR_ACT_NEXT)) {
                        led_color_mode = (led_color_mode + 1) % 5;
                        set_ws2812_color(led_color_mode);
                    }
                }
                draw_menu();
            }
        }

        if (oled_is_on) {
            loop_counter++;
            if (loop_counter % 20 == 0) { 
                draw_menu();
            }
        }
        rotary_pot_update();
        sleep_ms(10);
    }

    return 0;
}