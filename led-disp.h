#ifndef LED_DISP_H
#define LED_DISP_H

#include <stdint.h>
#include <stdbool.h>
#include "pico/stdlib.h"

#define HEIGHT 32
#define WIDTH 128

typedef struct {
    uint cs;
    uint8_t fb[WIDTH * HEIGHT / 8];
} oled_t;

extern oled_t oled1;
extern oled_t oled2;

void led_disp_init(void);
void led_disp_clear(oled_t *d);
void led_disp_draw_text(oled_t *d, int x, int y, const char *s, int scale);
void led_disp_show(oled_t *d);

#endif // LED_DISP_H