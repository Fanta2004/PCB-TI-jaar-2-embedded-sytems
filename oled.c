#include "oled.h"
#include "pins_config.h"
#include "font8x8.h"
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>

// Twee afzonderlijke framebuffers voor de twee 128x32 schermen
static uint8_t oled1_buffer[OLED_PAGES * OLED_WIDTH];
static uint8_t oled2_buffer[OLED_PAGES * OLED_WIDTH];

// Hulpfunctie: stuur commando's naar een specifiek display (display 1 of 2)
static inline void oled_write_cmds(int display_id, const uint8_t *cmds, size_t len) {
    gpio_put(PIN_OLED_DC, 0); // D/C laag = Commando
    
    if (display_id == 1) {
        gpio_put(PIN_OLED1_CS, 0);
        spi_write_blocking(OLED_SPI_PORT, cmds, len);
        gpio_put(PIN_OLED1_CS, 1);
    } else {
        gpio_put(PIN_OLED2_CS, 0);
        spi_write_blocking(OLED_SPI_PORT, cmds, len);
        gpio_put(PIN_OLED2_CS, 1);
    }
}

static inline void oled_write_cmd(int display_id, uint8_t cmd) {
    oled_write_cmds(display_id, &cmd, 1);
}

// Hulpfunctie: stuur pixel data naar een specifiek display
static inline void oled_write_data(int display_id, const uint8_t *data, size_t len) {
    gpio_put(PIN_OLED_DC, 1); // D/C hoog = Display data
    
    if (display_id == 1) {
        gpio_put(PIN_OLED1_CS, 0);
        spi_write_blocking(OLED_SPI_PORT, data, len);
        gpio_put(PIN_OLED1_CS, 1);
    } else {
        gpio_put(PIN_OLED2_CS, 0);
        spi_write_blocking(OLED_SPI_PORT, data, len);
        gpio_put(PIN_OLED2_CS, 1);
    }
}

// Interne initialisatieroutine per display
static void oled_init_single(int display_id) {
    static const uint8_t init_cmds[] = {
        0xAE,             // Display OFF
        0xD5, 0x80,       // Display Clock Divide Ratio
        0xA8, 0x1F,       // Multiplex ratio 31 (voor 32 beeldlijnen)
        0xD3, 0x00,       // Display offset = 0
        0x40,             // Startlijn = 0
        0x8D, 0x14,       // Charge pump inschakelen
        0x20, 0x02,       // Page Addressing Mode
        0xA1,             // Segment remap
        0xC8,             // COM output scan richting
        0xDA, 0x02,       // Sequential COM pins layout
        0x81, 0x8F,       // Contrast
        0xD9, 0xF1,       // Pre-charge periode
        0xDB, 0x40,       // VCOMH deselect level
        0xA4,             // Entire Display On resume
        0xA6              // Normale weergave
    };
    
    oled_write_cmds(display_id, init_cmds, sizeof(init_cmds));
    // Display ON gebeurt in oled_init() nadat de OLED-voeding (VBAT) aan is
}

void oled_init(void) {
    // 1. Hardware SPI interface opstarten
    spi_init(OLED_SPI_PORT, 2 * 1000 * 1000);
    spi_set_format(OLED_SPI_PORT, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);
    gpio_set_function(PIN_OLED_SCK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_OLED_MOSI, GPIO_FUNC_SPI);

    // 2. Besturingspinnen initialiseren
    gpio_init(PIN_OLED1_CS);
    gpio_set_dir(PIN_OLED1_CS, GPIO_OUT);
    gpio_put(PIN_OLED1_CS, 1);

    gpio_init(PIN_OLED2_CS);
    gpio_set_dir(PIN_OLED2_CS, GPIO_OUT);
    gpio_put(PIN_OLED2_CS, 1);

    gpio_init(PIN_OLED_DC);
    gpio_set_dir(PIN_OLED_DC, GPIO_OUT);
    gpio_put(PIN_OLED_DC, 0);

    gpio_init(PIN_OLED_RES);
    gpio_set_dir(PIN_OLED_RES, GPIO_OUT);
    gpio_put(PIN_OLED_RES, 1);

#ifdef PIN_OLED_VDDC
    // Pmod OLED power-FETs (actief laag): eerst uit, dan logica-voeding aan
    gpio_init(PIN_OLED_VBATC); gpio_set_dir(PIN_OLED_VBATC, GPIO_OUT); gpio_put(PIN_OLED_VBATC, 1);
    gpio_init(PIN_OLED_VDDC);  gpio_set_dir(PIN_OLED_VDDC,  GPIO_OUT); gpio_put(PIN_OLED_VDDC, 0);
#endif

    sleep_ms(20);

    // 3. Hardware reset cyclus uitvoeren voor beide schermen tegelijk
    gpio_put(PIN_OLED_RES, 1);
    sleep_ms(1);
    gpio_put(PIN_OLED_RES, 0);
    sleep_us(50);
    gpio_put(PIN_OLED_RES, 1);
    sleep_ms(5);

    // 4. Initialiseer en wis beide schermen apart
    oled_init_single(1);
    oled_init_single(2);

#ifdef PIN_OLED_VBATC
    gpio_put(PIN_OLED_VBATC, 0);   // OLED-paneelvoeding aan
    sleep_ms(100);                 // stabilisatietijd volgens Digilent
#endif
    oled_write_cmd(1, 0xAF);       // Display ON
    oled_write_cmd(2, 0xAF);

    oled_clear(1);
    oled_update(1);
    
    oled_clear(2);
    oled_update(2);
}

void oled_power_off(void) {
    oled_write_cmd(1, 0xAE); // Display 1 OFF
    oled_write_cmd(2, 0xAE); // Display 2 OFF
#ifdef PIN_OLED_VDDC
    gpio_put(PIN_OLED_VBATC, 1);   // eerst paneelvoeding uit
    sleep_ms(100);
    gpio_put(PIN_OLED_VDDC, 1);    // dan logica-voeding uit
#endif
}

void oled_clear(int display_id) {
    if (display_id == 1) {
        memset(oled1_buffer, 0, sizeof(oled1_buffer));
    } else {
        memset(oled2_buffer, 0, sizeof(oled2_buffer));
    }
}

void oled_fill(int display_id) {
    if (display_id == 1) {
        memset(oled1_buffer, 0xFF, sizeof(oled1_buffer));
    } else {
        memset(oled2_buffer, 0xFF, sizeof(oled2_buffer));
    }
}

void oled_update(int display_id) {
    for (uint8_t pagina = 0; pagina < OLED_PAGES; pagina++) {
        uint8_t page_cmds[3] = {
            (uint8_t)(0xB0 | pagina),
            0x00,
            0x10
        };
        oled_write_cmds(display_id, page_cmds, sizeof(page_cmds));
        
        if (display_id == 1) {
            oled_write_data(1, &oled1_buffer[pagina * OLED_WIDTH], OLED_WIDTH);
        } else {
            oled_write_data(2, &oled2_buffer[pagina * OLED_WIDTH], OLED_WIDTH);
        }
    }
}

void oled_draw_pixel(int display_id, int x, int y, bool color) {
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT) {
        return;
    }
    int pagina = y / 8;
    int bit    = y % 8;
    int index  = pagina * OLED_WIDTH + x;

    if (display_id == 1) {
        if (color) oled1_buffer[index] |= (1 << bit);
        else       oled1_buffer[index] &= ~(1 << bit);
    } else {
        if (color) oled2_buffer[index] |= (1 << bit);
        else       oled2_buffer[index] &= ~(1 << bit);
    }
}

void oled_draw_char(int display_id, int x, int y, char c) {
    if (c < 0x20 || c > 0x7F) {
        c = ' ';
    }
    const uint8_t *karakter_data = font8x8[c - 0x20];
    for (int col = 0; col < 8; col++) {
        uint8_t byte = karakter_data[col];
        for (int row = 0; row < 8; row++) {
            bool pixel = (byte >> row) & 1;
            oled_draw_pixel(display_id, x + col, y + row, pixel);
        }
    }
}

void oled_draw_string(int display_id, int x, int y, const char *str) {
    while (*str) {
        oled_draw_char(display_id, x, y, *str++);
        x += 8;
        if (x >= OLED_WIDTH) {
            break;
        }
    }
}

void oled_print_line(int display_id, int line, const char *str) {
    if (line < 0 || line >= OLED_PAGES) {
        return;
    }
    int y = line * 8;
    int x = 0;

    while (*str && x <= (OLED_WIDTH - 8)) {
        oled_draw_char(display_id, x, y, *str++);
        x += 8;
    }

    while (x <= (OLED_WIDTH - 8)) {
        oled_draw_char(display_id, x, y, ' ');
        x += 8;
    }
}

void oled_printf_line(int display_id, int line, const char *fmt, ...) {
    char tekst[32];
    va_list args;
    va_start(args, fmt);
    vsnprintf(tekst, sizeof(tekst), fmt, args);
    va_end(args);
    oled_print_line(display_id, line, tekst);
}

void oled_draw_line(int display_id, int x0, int y0, int x1, int y1, bool color) {
    int dx = abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (true) {
        oled_draw_pixel(display_id, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void oled_draw_rect(int display_id, int x, int y, int w, int h, bool fill, bool color) {
    if (fill) {
        for (int i = 0; i < h; i++) {
            for (int j = 0; j < w; j++) {
                oled_draw_pixel(display_id, x + j, y + i, color);
            }
        }
    } else {
        oled_draw_line(display_id, x, y, x + w - 1, y, color);
        oled_draw_line(display_id, x, y + h - 1, x + w - 1, y + h - 1, color);
        oled_draw_line(display_id, x, y, x, y + h - 1, color);
        oled_draw_line(display_id, x + w - 1, y, x + w - 1, y + h - 1, color);
    }
}