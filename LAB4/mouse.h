#ifndef _LCOM_MOUSE_H_
#define _LCOM_MOUSE_H_

#include <lcom/lcf.h>
#include <stdint.h>

/* --- MACROS --- */
#define IRQ_MOUSE        12
#define KBC_ST_REG       0x64
#define KBC_CMD_REG      0x64
#define KBC_OUT_BUF      0x60
#define KBC_IN_BUF       0x60
#define KBC_WRITE_MOUSE  0xD4

// Respostas do Rato
#define MOUSE_ACK        0xFA
#define MOUSE_NACK       0xFE
#define MOUSE_ERROR      0xFC

// Comandos do Rato
#define MOUSE_ENABLE_DT  0xF4
#define MOUSE_DISABLE_DT 0xF5

/* --- FUNÇÕES --- */
int (mouse_subscribe_int)(uint8_t *bit_no);
int (mouse_unsubscribe_int)();
void (mouse_ih)();
void (mouse_parse_packet)();
int (mouse_write_command)(uint8_t cmd);

#endif /* _LCOM_MOUSE_H_ */