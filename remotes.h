#ifndef REMOTES_H
#define REMOTES_H

#include <stdint.h>
#include <stddef.h>

// Sleutel = ((adres & 0xFF) << 8) | commando  (zelfde opbouw als voorheen)

// ==========================================
// Afstandsbediening 1 (origineel / school)
// ==========================================
#define REMOTE_SCHOOL_CMD_POWER   0x0154
#define REMOTE_SCHOOL_CMD_OK      0x0106
#define REMOTE_SCHOOL_CMD_PREV    0x011A
#define REMOTE_SCHOOL_CMD_NEXT    0x0148
#define REMOTE_SCHOOL_CMD_BACK    0x0116

// ==========================================
// Afstandsbediening Martijn
// ==========================================
#define REMOTE_MARTIJN_CMD_INPUT_1   0x0092
#define REMOTE_MARTIJN_CMD_INPUT_2   0x010A
#define REMOTE_MARTIJN_CMD_INPUT_3   0x0052
#define REMOTE_MARTIJN_CMD_INPUT_4   0x0112
#define REMOTE_MARTIJN_CMD_DISPLAY   0x0212
#define REMOTE_MARTIJN_CMD_LOOP      0x040A
#define REMOTE_MARTIJN_CMD_VOL_UP    0x004A
#define REMOTE_MARTIJN_CMD_MUTE      0x0412
#define REMOTE_MARTIJN_CMD_VOL_DOWN  0x008A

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

// Eén tabel voor alle afstandsbedieningen: knop-code -> actie.
// Een knop anders laten werken? Alleen de rechterkolom aanpassen.
typedef struct { uint16_t key; ir_action_t action; } ir_keymap_entry_t;

static const ir_keymap_entry_t ir_keymap[] = {
    // --- Remote 1 ---
    { REMOTE_SCHOOL_CMD_POWER,      IR_ACT_POWER  },
    { REMOTE_SCHOOL_CMD_OK,         IR_ACT_OK     },
    { REMOTE_SCHOOL_CMD_PREV,       IR_ACT_PREV   },
    { REMOTE_SCHOOL_CMD_NEXT,       IR_ACT_NEXT   },
    { REMOTE_SCHOOL_CMD_BACK,       IR_ACT_BACK   },
    // --- Remote Martijn ---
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

static inline ir_action_t remotes_lookup(uint16_t key) {
    for (size_t i = 0; i < sizeof(ir_keymap) / sizeof(ir_keymap[0]); i++) {
        if (ir_keymap[i].key == key) return ir_keymap[i].action;
    }
    return IR_ACT_NONE;
}

#endif // REMOTES_H
