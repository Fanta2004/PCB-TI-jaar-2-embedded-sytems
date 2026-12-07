#ifndef ROTARY_H
#define ROTARY_H

#include <stdbool.h>

void rotary_init(void);
void rotary_process(int *led_count, int *color_mode);

#endif