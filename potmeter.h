#ifndef POTMETER_H
#define POTMETER_H

#include <stdint.h>

void potmeter_init(void);
uint16_t potmeter_get_raw(void);   // laatste (gefilterde) ruwe ADC-waarde 0-4095
int potmeter_get_brightness(void); // Geeft een percentage terug (0 - 100%)

#endif