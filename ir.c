#include "ir.h"
#include "pins_config.h"
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "nec_rx.pio.h"

static PIO ir_pio = pio0;
static uint ir_sm = 0;

void ir_init(void) {
    // 1. Koppel GPIO pin aan PIO en stel pull-up in (TSDP34338 is active-low open-collector)
    pio_gpio_init(ir_pio, PIN_IR_DATA);
    pio_sm_set_consecutive_pindirs(ir_pio, ir_sm, PIN_IR_DATA, 1, false);
    gpio_pull_up(PIN_IR_DATA);

    // 2. Laad het PIO-programma in PIO0
    uint offset = pio_add_program(ir_pio, &nec_rx_program);
    pio_sm_config c = nec_rx_program_get_default_config(offset);

    // 3. Koppel de IN pin en JMP pin aan de IR GPIO pin
    sm_config_set_in_pins(&c, PIN_IR_DATA);
    sm_config_set_jmp_pin(&c, PIN_IR_DATA);

    // 4. Input Shift Register: shift_right = true (NEC zendt LSB eerst)
    //    autopush = true na 32 bits
    sm_config_set_in_shift(&c, true, true, 32);

    // 5. Koppel RX FIFO aaneen (8 woorden diep) om frame bursts te bufferen
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_RX);

    // 6. Klokdivider instellen:
    //    Precies 10 ticks per 562.5 us burst periode (frequentie = 17777.778 Hz)
    float div = (float)clock_get_hz(clk_sys) / (10.0f / 562.5e-6f);
    sm_config_set_clkdiv(&c, div);

    // 7. Initialiseer en start de state machine
    pio_sm_init(ir_pio, ir_sm, offset, &c);
    pio_sm_set_enabled(ir_pio, ir_sm, true);
}

// Interne helper om een 32-bits NEC frame te valideren en ontleden
static bool decode_nec_word(uint32_t raw, uint16_t *out_addr16, uint8_t *out_cmd) {
    uint8_t addr     = raw & 0xFF;
    uint8_t addr_inv = (raw >> 8) & 0xFF;
    uint8_t cmd      = (raw >> 16) & 0xFF;
    uint8_t cmd_inv  = (raw >> 24) & 0xFF;

    // Formele invariant: commando en zijn inverse moeten bitsgewijs complementair zijn
    if ((uint8_t)(cmd ^ cmd_inv) != 0xFF) {
        return false; // Beschadigd frame of omgevingsruis
    }

    if (out_cmd) {
        *out_cmd = cmd;
    }

    if (out_addr16) {
        // Indien standard NEC: addr_inv == ~addr -> 8-bit adres
        // Indien extended NEC: 16-bit adres = (addr_inv << 8) | addr
        *out_addr16 = ((uint16_t)addr_inv << 8) | (uint16_t)addr;
    }

    return true;
}

bool ir_poll_command(uint8_t *out_addr, uint8_t *out_cmd) {
    while (!pio_sm_is_rx_fifo_empty(ir_pio, ir_sm)) {
        uint32_t raw = pio_sm_get(ir_pio, ir_sm);
        uint16_t addr16 = 0;
        uint8_t cmd = 0;

        if (decode_nec_word(raw, &addr16, &cmd)) {
            // Null-dereference guard (audit counter-patch V-4a)
            if (out_addr) {
                *out_addr = (uint8_t)(addr16 & 0xFF);
            }
            if (out_cmd) {
                *out_cmd = cmd;
            }
            return true;
        }
    }
    return false;
}

bool ir_poll_command_16bit(uint16_t *out_addr, uint8_t *out_cmd) {
    while (!pio_sm_is_rx_fifo_empty(ir_pio, ir_sm)) {
        uint32_t raw = pio_sm_get(ir_pio, ir_sm);
        uint16_t addr16 = 0;
        uint8_t cmd = 0;

        if (decode_nec_word(raw, &addr16, &cmd)) {
            if (out_addr) {
                *out_addr = addr16;
            }
            if (out_cmd) {
                *out_cmd = cmd;
            }
            return true;
        }
    }
    return false;
}

bool ir_read_command(uint8_t *out_addr, uint8_t *out_cmd) {
    while (true) {
        uint32_t raw = pio_sm_get_blocking(ir_pio, ir_sm);
        uint16_t addr16 = 0;
        uint8_t cmd = 0;

        if (decode_nec_word(raw, &addr16, &cmd)) {
            if (out_addr) *out_addr = (uint8_t)(addr16 & 0xFF);
            if (out_cmd)  *out_cmd  = cmd;
            return true;
        }
    }
}

bool ir_poll_raw(uint32_t *out_raw) {
    if (pio_sm_is_rx_fifo_empty(ir_pio, ir_sm)) return false;
    *out_raw = pio_sm_get(ir_pio, ir_sm);
    return true;
}

bool ir_decode_nec(uint32_t raw, uint16_t *out_addr16, uint8_t *out_cmd) {
    return decode_nec_word(raw, out_addr16, out_cmd);
}
