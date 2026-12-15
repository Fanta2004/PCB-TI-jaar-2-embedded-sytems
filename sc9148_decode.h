#ifndef SC9148_DECODE_H
#define SC9148_DECODE_H
/*
 * Decoder voor afstandsbedieningen met de Silan SC9148B zender-chip (datasheet Rev 2.1).
 * Pure C, geen Pico-afhankelijkheden: wordt aangeroepen vanuit een GPIO-interrupt (ir.c).
 *
 * Signaal (a = 192 / 455 kHz = ~422 us), 12 bits per woord, 38 kHz carrier:
 *   bit "0": burst a,  pauze 3a        bit "1": burst 3a, pauze a
 *   woord  : C1 C2 C3 H S1 S2 D1 D2 D3 D4 D5 D6  (48a lang)
 *   single-shot toets: 60a stilte, woord, 80a stilte, woord
 *   continue toets   : idem, daarna 208a stilte en opnieuw 2 woorden zolang de toets ingedrukt is
 *
 * De IR-ontvanger (TSDP34338) is active-low: een burst = lijn LAAG.
 * We meten de breedte van elke burst: korter dan 2a = 0, langer = 1.
 *
 * Het 12-bit resultaat heeft de EERSTE ontvangen bit als LAAGSTE bit:
 *   bit0=C1 bit1=C2 bit2=C3 bit3=H bit4=S1 bit5=S2 bit6=D1 ... bit11=D6
 * (Zo zijn ook de REMOTE_MARTIJN_CMD_* waardes opgebouwd.)
 */
#include <stdint.h>
#include <stdbool.h>

#define SC9148_THRESHOLD_US   844     /* 2a: burst korter = bit 0, langer = bit 1 */
#define SC9148_MIN_MARK_US    200     /* kortere bursts = ruis */
#define SC9148_MAX_MARK_US    1800    /* langere bursts = geen SC9148 (bv. NEC-leader van 9 ms) */
#define SC9148_GAP_US         6000    /* stilte voor een nieuw woord (binnen een woord max ~1,3 ms) */
#define SC9148_DEDUP_US       80000   /* zelfde woord binnen 80 ms = herhaling van dezelfde frame-cyclus */

typedef struct {
    bool     active, in_mark, ready, have_last;
    uint8_t  nbits;
    uint16_t word, out_word, last_word;
    uint32_t fall_us, rise_us, out_us, last_us;
} sc9148_t;

static inline void sc9148_init(sc9148_t *d) {
    d->active = d->in_mark = d->ready = d->have_last = false;
    d->nbits = 0; d->word = d->out_word = d->last_word = 0;
    d->fall_us = d->rise_us = d->out_us = d->last_us = 0;
}

/* Voer elke flank in. level = lijnniveau NA de flank (false = laag = burst begint). */
static inline void sc9148_edge(sc9148_t *d, bool level, uint32_t now_us) {
    if (!level) {                                   /* dalend: burst begint */
        if (d->in_mark) return;
        if ((uint32_t)(now_us - d->rise_us) > SC9148_GAP_US) {   /* lange stilte -> nieuw woord */
            d->active = true; d->nbits = 0; d->word = 0;
        }
        d->fall_us = now_us;
        d->in_mark = true;
    } else {                                        /* stijgend: burst klaar */
        if (!d->in_mark) return;
        d->in_mark = false;
        d->rise_us = now_us;
        if (!d->active) return;
        uint32_t w = now_us - d->fall_us;
        if (w < SC9148_MIN_MARK_US || w > SC9148_MAX_MARK_US) { d->active = false; return; }
        if (w >= SC9148_THRESHOLD_US) d->word |= (uint16_t)(1u << d->nbits);
        if (++d->nbits == 12) {
            d->active = false;
            d->out_word = d->word;
            d->out_us = now_us;
            d->ready = true;
        }
    }
}

/* Toetsnummer 1..18 volgens de datasheet, of 0 als het woord geen enkele geldige toets is. */
static inline int sc9148_key_number(uint16_t w) {
    int h = (w >> 3) & 1, s1 = (w >> 4) & 1, s2 = (w >> 5) & 1;
    if (h + s1 + s2 != 1) return 0;
    uint16_t dbits = (uint16_t)((w >> 6) & 0x3F);
    int idx = 0, count = 0;
    for (int i = 0; i < 6; i++) if (dbits & (1u << i)) { idx = i + 1; count++; }
    if (count != 1) return 0;
    return (h ? 0 : (s1 ? 6 : 12)) + idx;
}

/* Haalt een nieuw, geldig woord op (dubbele frames worden weggefilterd). */
static inline bool sc9148_take(sc9148_t *d, uint16_t *out_word) {
    if (!d->ready) return false;
    d->ready = false;
    uint16_t w = d->out_word;
    uint32_t t = d->out_us;
    bool dup = d->have_last && (w == d->last_word) && ((uint32_t)(t - d->last_us) < SC9148_DEDUP_US);
    d->have_last = true; d->last_word = w; d->last_us = t;
    if (dup) return false;
    if (sc9148_key_number(w) == 0) return false;
    *out_word = w;
    return true;
}

#endif /* SC9148_DECODE_H */
