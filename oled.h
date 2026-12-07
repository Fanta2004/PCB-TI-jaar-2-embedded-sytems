#ifndef OLED_H
#define OLED_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define OLED_WIDTH   128
#define OLED_HEIGHT  32
#define OLED_PAGES   4

/**
 * @brief Initialiseert de SPI interface en beide Digilent Pmod OLED-schermen.
 */
void oled_init(void);

/**
 * @brief Schakelt beide OLED-schermen veilig uit.
 */
void oled_power_off(void);

/**
 * @brief Maakt de grafische buffer leeg (alles zwart) voor het opgegeven scherm (1 of 2).
 */
void oled_clear(int display_id);

/**
 * @brief Vult de grafische buffer (alles aan) voor het opgegeven scherm (1 of 2).
 */
void oled_fill(int display_id);

/**
 * @brief Stuurt de inhoud van de schermbuffer over SPI naar het opgegeven OLED-display (1 of 2).
 */
void oled_update(int display_id);

/**
 * @brief Tekent een pixel op coördinaat (x, y) voor het opgegeven scherm.
 * @param display_id 1 of 2
 * @param x X-positie (0 t/m 127)
 * @param y Y-positie (0 t/m 31)
 * @param color true voor aan, false voor uit
 */
void oled_draw_pixel(int display_id, int x, int y, bool color);

/**
 * @brief Tekent een karakter met het 8x8 font op coördinaat (x, y) voor het opgegeven scherm.
 */
void oled_draw_char(int display_id, int x, int y, char c);

/**
 * @brief Tekent een tekststring op coördinaat (x, y) voor het opgegeven scherm.
 */
void oled_draw_string(int display_id, int x, int y, const char *str);

/**
 * @brief Schrijft een regel tekst op regel 0, 1, 2 of 3 voor het opgegeven scherm.
 * @param display_id 1 of 2
 * @param line Regelnummer (0 t/m 3)
 * @param str  De weer te geven tekst (max 16 karakters per regel)
 */
void oled_print_line(int display_id, int line, const char *str);

/**
 * @brief Handige printf-achtige functie voor een specifieke regel op het opgegeven scherm.
 * @param display_id 1 of 2
 */
void oled_printf_line(int display_id, int line, const char *fmt, ...);

/**
 * @brief Tekent een lijn tussen (x0, y0) en (x1, y1) via Bresenham op het opgegeven scherm.
 */
void oled_draw_line(int display_id, int x0, int y0, int x1, int y1, bool color);

/**
 * @brief Tekent een rechthoek op het opgegeven scherm.
 */
void oled_draw_rect(int display_id, int x, int y, int w, int h, bool fill, bool color);

#endif // OLED_H