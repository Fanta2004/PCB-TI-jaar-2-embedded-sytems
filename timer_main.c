#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/timer.h"

static volatile bool timer_fired = false;
static volatile uint32_t event_counter = 0;

// Interrupt handler (ISR) - Wordt elke 100ms aangeroepen door de hardware
static bool repeating_timer_callback(struct repeating_timer *t) {
    timer_fired = true;
    event_counter++;
    return true; // Blijf herhalen
}

void print_timer_menu() {
    printf("\n=========================================\n");
    printf("=== TIMER INTERRUPT TEST (100ms) ===\n");
    printf("=========================================\n");
    printf("  [t] Timer AAN / UIT zetten\n");
    printf("  [q] Terug naar Hoofdmenu (stopt timer)\n");
    printf("=========================================\n\n");
    fflush(stdout);
}

void run_timer() {
    // 1. Wacht op actieve USB-verbinding
    while (!stdio_usb_connected()) {
        sleep_ms(100);
    }
    sleep_ms(200);

    // 2. Buffer leegmaken
    while (getchar_timeout_us(0) != PICO_ERROR_TIMEOUT) {}

    print_timer_menu();

    struct repeating_timer timer;
    bool timer_active = false;
    bool in_timer_menu = true;

    // Start de timer direct bij het openen van het menu
    add_repeating_timer_ms(-100, repeating_timer_callback, NULL, &timer);
    timer_active = true;
    printf("[TIMER] Gestart (100ms interval actief op achtergrond)\n");

    while (in_timer_menu) {
        // --- 1. TIMER EVENT AFHANDELING ---
        if (timer_fired) {
            timer_fired = false;

            // Print alleen elke 10e tik (1 seconde) een status-update om de terminal leesbaar te houden
            if (event_counter % 10 == 0) {
                printf("[TIMER TICK] %u ms verstreken (Tellers: %u interrupts)\n", event_counter * 100, event_counter);
                fflush(stdout);
            }
        }

        // --- 2. TOETSENBORD INVOER ---
        int c = getchar_timeout_us(0);
        if (c != PICO_ERROR_TIMEOUT) {
            switch (c) {
                case 't':
                case 'T':
                    if (timer_active) {
                        cancel_repeating_timer(&timer);
                        timer_active = false;
                        printf("\n[TIMER] UITGEZET\n\n");
                    } else {
                        add_repeating_timer_ms(-100, repeating_timer_callback, NULL, &timer);
                        timer_active = true;
                        printf("\n[TIMER] AANGEZET (100ms interval)\n\n");
                    }
                    break;

                case 'q':
                case 'Q':
                case 'm':
                case 'M':
                    in_timer_menu = false; // Verlaat deze functie -> gaat terug naar main/hoofdmenu
                    break;
            }
            fflush(stdout);
        }

        sleep_ms(10);
    }

    // Nette opschoning: stop de timer altijd bij het verlaten van deze test
    if (timer_active) {
        cancel_repeating_timer(&timer);
    }
    
    printf("\n--> Timer gestopt. Terugkeren naar hoofdmenu...\n\n");
    sleep_ms(500);
}