#ifndef REMOTES_H
#define REMOTES_H

#include <stdint.h>
#include <stddef.h>

// Logische acties waar het programma mee werkt
typedef enum {
    IR_ACT_NONE = 0,
    IR_ACT_POWER,
    IR_ACT_OK,
    IR_ACT_PREV,
    IR_ACT_NEXT,
    IR_ACT_BACK,
    IR_ACT_GOTO_1,   // direct naar menu-item 1..4
    IR_ACT_GOTO_2,
    IR_ACT_GOTO_3,
    IR_ACT_GOTO_4
} ir_action_t;

typedef struct { uint16_t code; ir_action_t action; } ir_keymap_entry_t;

// ==========================================
// Afstandsbediening 1 (NEC)
// code = ((adres & 0xFF) << 8) | commando
// ==========================================
#define REMOTE_SCHOOL_CMD_POWER   0x0154
#define REMOTE_SCHOOL_CMD_OK      0x0106
#define REMOTE_SCHOOL_CMD_PREV    0x011A
#define REMOTE_SCHOOL_CMD_NEXT    0x0148
#define REMOTE_SCHOOL_CMD_BACK    0x0116

// ==========================================
// Afstandsbediening Martijn  (chip: SC9148B, geen NEC!)
// code = 12-bit woord, eerste ontvangen bit = laagste bit (zie sc9148_decode.h)
// Tussen haakjes: toetsnummer volgens de SC9148B-datasheet
// ==========================================
#define REMOTE_MARTIJN_CMD_INPUT_1   0x0092   // toets 8
#define REMOTE_MARTIJN_CMD_INPUT_2   0x010A   // toets 3  (continu)
#define REMOTE_MARTIJN_CMD_INPUT_3   0x0052   // toets 7
#define REMOTE_MARTIJN_CMD_INPUT_4   0x0112   // toets 9
#define REMOTE_MARTIJN_CMD_DISPLAY   0x0212   // toets 10
#define REMOTE_MARTIJN_CMD_LOOP      0x040A   // toets 5  (continu)
#define REMOTE_MARTIJN_CMD_VOL_UP    0x004A   // toets 1  (continu)
#define REMOTE_MARTIJN_CMD_MUTE      0x0412   // toets 11
#define REMOTE_MARTIJN_CMD_VOL_DOWN  0x008A   // toets 2  (continu)

// Toetsen -> acties. Een knop anders laten werken? Alleen de rechterkolom aanpassen.
static const ir_keymap_entry_t nec_keymap[] = {
    { REMOTE_SCHOOL_CMD_POWER,  IR_ACT_POWER },
    { REMOTE_SCHOOL_CMD_OK,     IR_ACT_OK    },
    { REMOTE_SCHOOL_CMD_PREV,   IR_ACT_PREV  },
    { REMOTE_SCHOOL_CMD_NEXT,   IR_ACT_NEXT  },
    { REMOTE_SCHOOL_CMD_BACK,   IR_ACT_BACK  },
};

static const ir_keymap_entry_t sc9148_keymap[] = {
    { REMOTE_MARTIJN_CMD_INPUT_1,   IR_ACT_GOTO_1 },  // Encoder
    { REMOTE_MARTIJN_CMD_INPUT_2,   IR_ACT_GOTO_2 },  // ADC
    { REMOTE_MARTIJN_CMD_INPUT_3,   IR_ACT_GOTO_3 },  // Timer
    { REMOTE_MARTIJN_CMD_INPUT_4,   IR_ACT_GOTO_4 },  // LEDs
    { REMOTE_MARTIJN_CMD_DISPLAY,   IR_ACT_POWER  },  // scherm aan/uit
    { REMOTE_MARTIJN_CMD_LOOP,      IR_ACT_BACK   },  // terug naar hoofdmenu
    { REMOTE_MARTIJN_CMD_VOL_UP,    IR_ACT_NEXT   },
    { REMOTE_MARTIJN_CMD_VOL_DOWN,  IR_ACT_PREV   },
    { REMOTE_MARTIJN_CMD_MUTE,      IR_ACT_OK     },
};

static inline ir_action_t remotes_lookup_in(const ir_keymap_entry_t *map, size_t n, uint16_t code) {
    for (size_t i = 0; i < n; i++) if (map[i].code == code) return map[i].action;
    return IR_ACT_NONE;
}
// NEC: eerst de volledige code (adres+commando). Past die niet, dan alleen op het commando-byte,
// net als in de oorspronkelijke code (dan werkt de remote ook als het adres afwijkt).
static inline ir_action_t remotes_lookup_nec(uint16_t key) {
    const size_t n = sizeof(nec_keymap) / sizeof(nec_keymap[0]);
    ir_action_t act = remotes_lookup_in(nec_keymap, n, key);
    if (act != IR_ACT_NONE) return act;
    for (size_t i = 0; i < n; i++) {
        if ((nec_keymap[i].code & 0xFF) == (key & 0xFF)) return nec_keymap[i].action;
    }
    return IR_ACT_NONE;
}
static inline ir_action_t remotes_lookup_sc9148(uint16_t word) {
    return remotes_lookup_in(sc9148_keymap, sizeof(sc9148_keymap) / sizeof(sc9148_keymap[0]), word);
}

#endif // REMOTES_H
