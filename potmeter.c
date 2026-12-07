#include "potmeter.h"
#include "pins.h"
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include <stdlib.h>

#define SAMPLES 24

// Look-Up Table (LUT) voor logaritmische/soepele regeling
static const uint16_t pot_log_lut[100] = {
   0, 0, 1, 3, 6, 10, 15, 20, 
   26, 33, 41, 50, 60, 70, 81, 94, 
   106, 120, 135, 150, 167, 184, 202, 221, 
   240, 261, 282, 304, 327, 351, 376, 401, 
   427, 455, 482, 511, 541, 571, 603, 635, 
   668, 702, 737, 772, 808, 846, 884, 922, 
   962, 1003, 1044, 1086, 1129, 1173, 1218, 1263, 
   1310, 1357, 1405, 1454, 1504, 1554, 1606, 1658, 
   1711, 1765, 1820, 1875, 1931, 1989, 2047, 2106, 
   2165, 2226, 2287, 2350, 2413, 2477, 2541, 2607, 
   2674, 2741, 2809, 2878, 2948, 3018, 3090, 3162, 
   3235, 3309, 3384, 3459, 3536, 3613, 3691, 3770, 
   3850, 3931, 4012, 4095
};

static uint16_t last_raw_value = 0;

void potmeter_init(void) {
    adc_init();
    adc_gpio_init(POT_GPIO_PIN);
    adc_select_input(POT_ADC_CHANNEL);
    last_raw_value = 0;
}

static uint16_t read_adc_averaged() {
    uint32_t sum = 0;
    for (int i = 0; i < SAMPLES; i++) {
        sum += adc_read();
        sleep_us(100);
    }
    return (uint16_t)(sum / SAMPLES);
}

uint16_t potmeter_get_raw(void) {
    return last_raw_value;
}

int potmeter_get_brightness(void) {
    uint16_t raw_val = read_adc_averaged();

    // Deadzone filter tegen kleine ruis-schommelingen
    int diff = (int)raw_val - (int)last_raw_value;
    if (abs(diff) < 15) {
        raw_val = last_raw_value;
    } else {
        last_raw_value = raw_val;
    }

    // Omrekenen via LUT naar percentage (0 - 100%)
    uint8_t index = (raw_val * 99) / 4095;
    if (index > 99) index = 99;

    uint16_t lut_val = pot_log_lut[index];
    int percentage = (int)((lut_val * 100) / 4095);
    if (percentage > 100) percentage = 100;

    return percentage;
}