#ifndef LEDS_H
#define LEDS_H

#include <stdint.h>

void leds_init(void);
void update_leds(int active_count, int color_mode, int brightness_percent);

#endif