# rpl – Rotary + Potmeter + WS2812B library (Raspberry Pi Pico)

Eén kleine library die drie dingen combineert:

| Onderdeel | Doet |
|---|---|
| Rotary encoder (draaien) | aantal LEDs dat aan staat (0 – `RPL_NUM_LEDS`) |
| Rotary encoder (drukknop) | wisselt de kleur: uit → rood → groen → blauw → wit → uit … |
| Potmeter | helderheid 0–100 % (soepele curve via lookup-table) |

## Bestanden

```
rpl.h           <- include deze in je eigen code (met uitleg per functie)
rpl.c           <- implementatie
rpl_config.h    <- pinnen en instellingen (standaardwaarden)
example_main.c  <- voorbeeld, niet nodig in je project
```

## Installeren (3 stappen)

**1. Kopieer** `rpl.h`, `rpl.c` en `rpl_config.h` naar je project.

**2. CMakeLists.txt** aanpassen:

```cmake
add_executable(mijnproject
    main.c
    rpl.c            # <-- toevoegen
)

target_link_libraries(mijnproject
    pico_stdlib
    hardware_pio     # <-- deze 3 zijn nodig voor rpl
    hardware_adc
    hardware_clocks
)
```

**3. In je code:**

```c
#include "rpl.h"

int main(void) {
    stdio_init_all();
    rpl_init();                    // eenmalig

    while (true) {
        rpl_update();              // elke ronde van de lus
        // ... jouw eigen code ...
        sleep_ms(5);
    }
}
```

## Pinnen of instellingen aanpassen

Standaard: encoder CLK=GP10, DT=GP11, SW=GP15, WS2812=GP13, potmeter=GP27, 8 LEDs.
Andere pinnen? Zet dit in je `CMakeLists.txt`, je hoeft de library zelf niet te wijzigen:

```cmake
target_compile_definitions(mijnproject PRIVATE
    RPL_PIN_ENCODER_CLK=2
    RPL_PIN_ENCODER_DT=3
    RPL_PIN_ENCODER_SW=4
    RPL_PIN_WS2812=5
    RPL_PIN_POT=26          # alleen 26, 27 of 28
    RPL_NUM_LEDS=16
    RPL_PIO=pio0            # als jouw code pio1 al gebruikt
)
```

Alle opties staan met uitleg in `rpl_config.h`.

## Functies

| Functie | Betekenis |
|---|---|
| `rpl_init()` | Start alles. Eenmalig. |
| `rpl_update()` | Verwerkt invoer en stuurt de LEDs aan. Elke lus aanroepen. Geeft `true` bij een wijziging. |
| `rpl_get_led_count()` | Aantal LEDs dat aan staat |
| `rpl_get_color()` | Huidige kleur (`RPL_COLOR_OFF/RED/GREEN/BLUE/WHITE`) |
| `rpl_get_brightness()` | Helderheid in % (0–100) |
| `rpl_get_raw()` | Ruwe ADC-waarde (0–4095) |
| `rpl_get_position()` | Encoder-teller (+1 rechtsom, −1 linksom, onbegrensd) |
| `rpl_reset_position()` | Teller terug naar 0 |
| `rpl_color_name(kleur)` | Kleurnaam als tekst voor je display |
| `rpl_set_led_count(n)` | Zelf het aantal LEDs zetten (bv. via IR) |
| `rpl_set_color(kleur)` | Zelf de kleur zetten |
| `rpl_next_color()` | Volgende kleur (bv. voor een OK-toets op de afstandsbediening) |
| `rpl_button_pressed()` | Eén keer `true` per knopdruk (alleen met `RPL_BUTTON_CYCLES_COLOR 0`) |

## Tips

- Roep `rpl_update()` minstens elke ~10 ms aan, anders mis je draaistappen.
  De potmeter wordt zelf beperkt tot 1 meting per 10 ms (`RPL_POT_INTERVAL_MS`).
- De library gebruikt **1 state machine van `RPL_PIO`** voor de LED-strip. Als jouw
  eigen code pio1 al volledig gebruikt, kies dan `RPL_PIO=pio0`.
- De ADC wordt door de library geïnitialiseerd (`adc_init()`); dat is veilig als je
  het zelf ook nog een keer doet.
- Wil je zelf de knop afhandelen (bv. iets anders dan kleur wisselen)? Zet
  `RPL_BUTTON_CYCLES_COLOR=0` en gebruik `rpl_button_pressed()`.

## Voorbeeld: koppelen aan een eigen menu/scherm

```c
if (rpl_update()) {
    // alleen hertekenen als er iets veranderd is
    mijn_scherm_regel(1, "Kleur: %s", rpl_color_name(rpl_get_color()));
    mijn_scherm_regel(2, "LED:%d/%d Hel:%3d%%",
                      rpl_get_led_count(), RPL_NUM_LEDS, rpl_get_brightness());
}

// Via IR-afstandsbediening:
if (ir_toets == IR_OK)    rpl_next_color();
if (ir_toets == IR_PLUS)  rpl_set_led_count(rpl_get_led_count() + 1);
if (ir_toets == IR_MIN)   rpl_set_led_count(rpl_get_led_count() - 1);
```

## Overstappen vanuit je oude losse bestanden

| Oud | Nieuw |
|---|---|
| `rotary_pot_init()` | `rpl_init()` |
| `rotary_pot_update()` | `rpl_update()` |
| `rotary_pot_get_led_count()` | `rpl_get_led_count()` |
| `rotary_pot_get_color_mode()` (int 0–4) | `rpl_get_color()` (enum, zelfde waarden) |
| `rotary_pot_set_color_mode(m)` | `rpl_set_color(m)` |
| `rotary_pot_get_brightness()` | `rpl_get_brightness()` |
| `rotary_pot_get_raw()` | `rpl_get_raw()` |
| `rotary_pot_get_position()` | `rpl_get_position()` |

In je CMake kun je `leds.c rotary.c potmeter.c rotary_pot_logic.c` vervangen door `rpl.c`.
`leds.h/.c`, `rotary.h/.c`, `potmeter.h/.c`, `rotary_pot_logic.h/.c` en `pins.h` zijn dan niet meer nodig.

## Wat er t.o.v. je oude code is verbeterd

- **Bug:** `rotary_pot_get_position()` riep zichzelf aan (oneindige recursie → crash zodra je
  `embedsyst.c` hem aanroept). Nu is er een echte, onbegrensde encoder-teller.
- **Knop:** hield je de knop ingedrukt, dan wisselde de kleur elke 200 ms door. Nu één wissel per druk.
- **Namen:** `ENCODER_CLK`, `NUM_LEDS`, `WS2812_PIN` enz. kunnen botsen met defines in andermans
  code. Alles heeft nu het voorvoegsel `RPL_` / `rpl_`.
- **PIO en pinnen** zijn instelbaar zonder de library aan te passen.
- `rotary_pot_logic.h` miste `#include <stdint.h>` (voor `uint16_t`).
- Geen `printf` meer in de library (aan te zetten met `RPL_DEBUG=1`).
- De potmeter-uitlezing blokkeert nu hooguit 1× per 10 ms (~2,4 ms) i.p.v. bij elke aanroep.
- `adc_select_input()` wordt vóór elke meting gezet, zodat andere ADC-code niet in de weg zit.
