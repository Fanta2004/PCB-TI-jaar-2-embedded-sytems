/**
 * rpl.h  -  "Rotary + Potmeter + LEDs" library voor de Raspberry Pi Pico (RP2040)
 *
 * Wat doet het?
 *   - Een rotary encoder bepaalt HOEVEEL LEDs van de WS2812B strip aan staan.
 *   - De drukknop van de encoder wisselt de KLEUR (uit/rood/groen/blauw/wit).
 *   - Een potmeter bepaalt de HELDERHEID (0-100 %, soepele curve via lookup-table).
 *
 * Gebruik in 3 stappen:
 *   1.  rpl_init();               // eenmalig, vóór je hoofdlus
 *   2.  rpl_update();             // elke ronde van je while(true)-lus aanroepen
 *   3.  rpl_get_...()             // waarden uitlezen voor je eigen scherm / logica
 *
 * De library is NIET-blokkerend (op de korte potmetermeting van ~2 ms na) en
 * gebruikt geen interrupts, dus hij past in elke hoofdlus. Roep rpl_update()
 * minstens ~elke 10 ms aan, anders mis je snelle draaibewegingen.
 *
 * Instellingen (pinnen, aantal LEDs, PIO, ...) staan in rpl_config.h.
 */
#ifndef RPL_H
#define RPL_H

#include <stdint.h>
#include <stdbool.h>
#include "rpl_config.h"

/** Beschikbare kleuren. De waarden zijn gelijk aan de oude "color_mode" (0-4). */
typedef enum {
    RPL_COLOR_OFF = 0,
    RPL_COLOR_RED,
    RPL_COLOR_GREEN,
    RPL_COLOR_BLUE,
    RPL_COLOR_WHITE,
    RPL_COLOR_COUNT          /* aantal kleuren (= 5), geen echte kleur */
} rpl_color_t;

/* ------------------------------------------------------------------ */
/*  Basis                                                             */
/* ------------------------------------------------------------------ */

/** Initialiseert encoder-pinnen, ADC (potmeter) en de WS2812B strip. Eenmalig aanroepen. */
void rpl_init(void);

/**
 * Verwerkt encoder, knop en potmeter en werkt de LEDs bij als er iets veranderd is.
 * Aanroepen in elke ronde van je hoofdlus.
 *
 * @return true als er in deze ronde iets is veranderd (aantal LEDs, kleur,
 *         helderheid of encoder-positie). Handig om je scherm alleen dan te verversen.
 */
bool rpl_update(void);

/* ------------------------------------------------------------------ */
/*  Uitlezen                                                          */
/* ------------------------------------------------------------------ */

/** Aantal LEDs dat aan staat (0 .. RPL_NUM_LEDS). */
int         rpl_get_led_count(void);

/** Huidige kleur. */
rpl_color_t rpl_get_color(void);

/** Helderheid in procent (0-100), na filter en lookup-curve. */
int         rpl_get_brightness(void);

/** Ruwe (gefilterde) ADC-waarde van de potmeter (0-4095). */
uint16_t    rpl_get_raw(void);

/**
 * Encoder-positie: telt +1 per draaistap rechtsom en -1 per stap linksom.
 * Is NIET begrensd (in tegenstelling tot het aantal LEDs), dus bruikbaar als
 * "menu-teller". Begint op 0 en loopt door tot je rpl_reset_position() aanroept.
 */
int         rpl_get_position(void);

/** Zet de encoder-positie terug op 0. */
void        rpl_reset_position(void);

/** Naam van een kleur als tekst, bv. "ROOD". Handig voor je display. */
const char *rpl_color_name(rpl_color_t color);

/* ------------------------------------------------------------------ */
/*  Zelf instellen (bv. via IR-afstandsbediening of menu)             */
/* ------------------------------------------------------------------ */

/** Zet het aantal LEDs dat aan staat (wordt begrensd tussen 0 en RPL_NUM_LEDS). */
void rpl_set_led_count(int count);

/** Zet de kleur. */
void rpl_set_color(rpl_color_t color);

/** Ga naar de volgende kleur (na wit weer naar uit). Handig voor een "OK"-toets. */
void rpl_next_color(void);

/* ------------------------------------------------------------------ */
/*  Alleen als RPL_BUTTON_CYCLES_COLOR == 0                            */
/* ------------------------------------------------------------------ */

/** @return true precies één keer per druk op de encoder-knop (met debounce). */
bool rpl_button_pressed(void);

#endif /* RPL_H */
