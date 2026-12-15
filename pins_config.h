#ifndef PINS_CONFIG_H
#define PINS_CONFIG_H

#include "hardware/spi.h"

// ============================================================
//  PIN-PROFIEL KIEZEN
//    0 = SCHOOL-bord   (2 OLED's, IR op GP23)
//    1 = ZELFTEST-bord (1 OLED met power-FETs, IR op GP6)
// ============================================================
#define USE_SELFTEST_PINS   0

// ------------------------------------------------------------
//  Gedeeld door beide profielen
// ------------------------------------------------------------
#define OLED_SPI_PORT           spi0
#define OLED_SPI_BAUDRATE       (8 * 1000 * 1000)
#define PIN_OLED_SCK            18
#define PIN_OLED_MOSI           19
#define PIN_OLED1_CS            17
#define PIN_OLED_DC             16

// Menu-encoder en menu-LED-strip (hoofdprogramma)
#define MENU_ENCODER_CLK        2
#define MENU_ENCODER_DT         3
#define MENU_ENCODER_SW         4
#define MENU_WS2812_PIN         5
#define MENU_NUM_LEDS           8
// Zit er echt een tweede draaiknop met drukknop op GP2/3/4? Zo niet: zet op 0.
// (Losse, niet-aangesloten pinnen vangen storing op, bv. van de LED-strip op GP5.)
#define MENU_ENCODER_PRESENT    1
#define MENU_BRIGHTNESS_PERCENT 1

// ------------------------------------------------------------
//  Profiel-specifiek
// ------------------------------------------------------------
#if USE_SELFTEST_PINS == 0
    // ===== SCHOOL =====
    #define PIN_IR_DATA         23
    #define PIN_OLED2_CS        6
    #define PIN_OLED_RES        22
    // Pmod pin 9 (VBATC) en 10 (VDDC) zijn NC -> niet gedefinieerd

#else
    // ===== ZELFTEST =====
    #define PIN_IR_DATA         6
    #define PIN_OLED2_CS        7    // Er hangt geen 2e display: dummy-pin, laat vrij
    #define PIN_OLED_RES        20
    #define PIN_OLED_VBATC      21   // OLED-voeding FET, actief laag
    #define PIN_OLED_VDDC       22   // Logica-voeding FET, actief laag
#endif

#endif // PINS_CONFIG_H
