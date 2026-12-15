/**
 * rpl_config.h  -  Instellingen voor de rotary + potmeter + WS2812B library
 *
 * Alle waarden hieronder zijn standaardwaarden. Je hoeft dit bestand NIET aan te
 * passen: je kunt ze overschrijven vanuit je eigen CMakeLists.txt, bijvoorbeeld:
 *
 *     target_compile_definitions(mijnproject PRIVATE
 *         RPL_PIN_ENCODER_CLK=2
 *         RPL_PIN_ENCODER_DT=3
 *         RPL_PIN_ENCODER_SW=4
 *         RPL_PIN_WS2812=5
 *         RPL_NUM_LEDS=16
 *     )
 *
 * Of je zet ze in je eigen code VOOR je "rpl.h" included:
 *     #define RPL_PIN_WS2812 5
 *     #include "rpl.h"
 *   (let op: dat werkt alleen als rpl.c dezelfde defines ziet, dus CMake is veiliger.)
 */
#ifndef RPL_CONFIG_H
#define RPL_CONFIG_H

/* ---------- Pinnen (GPIO-nummers) ---------- */
#ifndef RPL_PIN_ENCODER_CLK
#define RPL_PIN_ENCODER_CLK   10   /* rotary encoder CLK (A) */
#endif
#ifndef RPL_PIN_ENCODER_DT
#define RPL_PIN_ENCODER_DT    11   /* rotary encoder DT  (B) */
#endif
#ifndef RPL_PIN_ENCODER_SW
#define RPL_PIN_ENCODER_SW    15   /* rotary encoder drukknop (naar GND) */
#endif
#ifndef RPL_PIN_WS2812
#define RPL_PIN_WS2812        13   /* data-ingang van de WS2812B strip */
#endif
#ifndef RPL_PIN_POT
#define RPL_PIN_POT           27   /* potmeter: ALLEEN GPIO 26, 27 of 28 (ADC0..2) */
#endif

/* ---------- LED strip ---------- */
#ifndef RPL_NUM_LEDS
#define RPL_NUM_LEDS          5    /* aantal LEDs op de strip */
#endif
#ifndef RPL_START_LED_COUNT
#define RPL_START_LED_COUNT   2    /* aantal LEDs dat bij opstarten aan staat */
#endif
#ifndef RPL_START_COLOR
#define RPL_START_COLOR       1    /* 0=uit 1=rood 2=groen 3=blauw 4=wit */
#endif

/* ---------- PIO ---------- */
/* Welke PIO gebruikt wordt voor de LED-strip. Gebruikt jouw IR-code pio1? Kies dan pio0. */
#ifndef RPL_PIO
#define RPL_PIO               pio1
#endif

/* ---------- Gedrag ---------- */
#ifndef RPL_BUTTON_CYCLES_COLOR
#define RPL_BUTTON_CYCLES_COLOR 1  /* 1 = drukknop wisselt automatisch van kleur, 0 = zelf afhandelen */
#endif
#ifndef RPL_ENCODER_DEBOUNCE_US
#define RPL_ENCODER_DEBOUNCE_US 3000     /* 3 ms */
#endif
#ifndef RPL_BUTTON_DEBOUNCE_US
#define RPL_BUTTON_DEBOUNCE_US  50000    /* 50 ms */
#endif
#ifndef RPL_POT_SAMPLES
#define RPL_POT_SAMPLES       24   /* aantal ADC-metingen dat gemiddeld wordt */
#endif
#ifndef RPL_POT_DEADZONE
#define RPL_POT_DEADZONE      15   /* ruisfilter: kleinere schommelingen (in ADC-stappen) negeren */
#endif
#ifndef RPL_POT_RAW_MIN
#define RPL_POT_RAW_MIN       0      /* laagste ruwe ADC-waarde die jouw potmeter echt haalt */
#endif
#ifndef RPL_POT_RAW_MAX
#define RPL_POT_RAW_MAX       4075   /* hoogste waarde die de potmeter haalt (minus marge); daarboven = 100 % */
#endif
#ifndef RPL_POT_INTERVAL_MS
#define RPL_POT_INTERVAL_MS   10   /* potmeter maximaal elke 10 ms meten (meting kost ~2,4 ms) */
#endif
#ifndef RPL_DEBUG
#define RPL_DEBUG             0    /* 1 = printf bij elke wijziging (stdio moet aan staan) */
#endif

#endif /* RPL_CONFIG_H */
