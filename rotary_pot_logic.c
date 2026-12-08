#include <stdio.h>
#include "pico/stdlib.h"
#include "pins.h"
#include "leds.h"
#include "rotary.h"
#include "potmeter.h"
#include "rotary_pot_logic.h"

static int led_count = 2;   
static int color_mode = 1;  
static int last_led_count = -1;
static int last_color_mode = -1;
static int last_brightness = -1;
static int brightness_now = 0;

void rotary_pot_init(void) {
    leds_init();
    rotary_init();
    potmeter_init();
}

void rotary_pot_update(void) {
    // 1. Verwerk invoer van de rotary encoder
    rotary_process(&led_count, &color_mode);

    // 2. Lees de actuele helderheid uit via de potmeter
    int brightness = potmeter_get_brightness();
    brightness_now = brightness;

    // 3. Update de LEDs als er iets wijzigt
    if (led_count != last_led_count || color_mode != last_color_mode || brightness != last_brightness) {
        update_leds(led_count, color_mode, brightness);
        printf("LEDs: %d | Kleur: %d | Helderheid: %d%%\n", led_count, color_mode, brightness);
        
        last_led_count = led_count;
        last_color_mode = color_mode;
        last_brightness = brightness;
    }
}
int rotary_pot_get_brightness(void) { return brightness_now; }
uint16_t rotary_pot_get_raw(void)  { return potmeter_get_raw(); }
int rotary_pot_get_led_count(void)  { return led_count; }
int rotary_pot_get_color_mode(void) { return color_mode; }
void rotary_pot_set_color_mode(int mode) { color_mode = mode; }
