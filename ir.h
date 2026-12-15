#ifndef IR_H
#define IR_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Start de NEC-ontvanger (PIO0) en de SC9148B-decoder (GPIO-interrupt) op dezelfde IR-pin
void ir_init(void);

// --- NEC (remote 1) ---
bool ir_poll_raw(uint32_t *out_raw);                                   // ruw 32-bits frame
bool ir_decode_nec(uint32_t raw, uint16_t *out_addr16, uint8_t *out_cmd); // valideert cmd/inverse
bool ir_poll_command(uint8_t *out_addr, uint8_t *out_cmd);
bool ir_poll_command_16bit(uint16_t *out_addr, uint8_t *out_cmd);
bool ir_read_command(uint8_t *out_addr, uint8_t *out_cmd);             // blokkerend

// --- SC9148B (remote Martijn) ---
// Geeft true bij een nieuwe toetsdruk; out_word = 12-bit woord (zie sc9148_decode.h)
bool ir_poll_sc9148(uint16_t *out_word);

#ifdef __cplusplus
}
#endif

#endif // IR_H
