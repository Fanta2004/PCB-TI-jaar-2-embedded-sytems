#ifndef IR_H
#define IR_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialiseert de PIO state machine en GPIO voor de NEC IR ontvanger
void ir_init(void);

// Pollt non-blocking of er een geldig NEC commando is ontvangen
// Ondersteunt zowel standaard NEC als extended NEC
bool ir_poll_command(uint8_t *out_addr, uint8_t *out_cmd);

// Pollt non-blocking met 16-bits adres (voor extended NEC afstandsbedieningen)
bool ir_poll_command_16bit(uint16_t *out_addr, uint8_t *out_cmd);

// Haalt één ruw 32-bits frame uit de FIFO, zonder validatie (voor debug / niet-NEC remotes)
bool ir_poll_raw(uint32_t *out_raw);

// Valideert een ruw frame als NEC (cmd + inverse cmd). false = geen geldig NEC
bool ir_decode_nec(uint32_t raw, uint16_t *out_addr16, uint8_t *out_cmd);

// Blokkerende variant (wacht tot er een commando binnenkomt)
bool ir_read_command(uint8_t *out_addr, uint8_t *out_cmd);

#ifdef __cplusplus
}
#endif

#endif // IR_H
