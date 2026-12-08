#ifndef ROTARY_POT_LOGIC_H
#define ROTARY_POT_LOGIC_H

void rotary_pot_init(void);
void rotary_pot_update(void);
int rotary_pot_get_brightness(void);
int rotary_pot_get_led_count(void);
int rotary_pot_get_color_mode(void);
void rotary_pot_set_color_mode(int mode);      // 0-100 %
uint16_t rotary_pot_get_raw(void);        // 0-4095

#endif