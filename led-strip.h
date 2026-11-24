#ifndef LED_STRIP_H
#define LED_STRIP_H

#include <stdint.h>
#include <stddef.h>

#define WS_PIN     6
#define RESET_US   300
#define NUM_LEDS   1

typedef struct {
    uint8_t r, g, b;
} rgb_t;

int  led_strip_init(void);
void ws_show(const rgb_t *leds, size_t n);
void ws_fill(rgb_t *leds, size_t n, rgb_t color);

#endif // LED_STRIP_H