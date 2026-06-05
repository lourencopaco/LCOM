#ifndef _MOUSE_H_
#define _MOUSE_H_

#include <lcom/lcf.h>
#include <stdint.h>
#include "i8254.h"

#define KBC_IRQ12        12
#define KBC_ST_REG      0x64
#define KBC_CMD_REG     0x64
#define KBC_OUT_BUF     0x60
#define KBC_IN_BUF      0x60

#define KBC_OBF         BIT(0)   
#define KBC_ST_IBF      BIT(1)   
#define KBC_MOUSE_DATA  BIT(5)   
#define KBC_TIMEOUT_ERR BIT(6)
#define KBC_PARITY_ERR  BIT(7)

#define KBC_CMD_INT     BIT(0)
#define KBC_CMD_INT2    BIT(1)
#define KBC_CMD_DIS     BIT(4)
#define KBC_CMD_DIS2    BIT(5)

#define KBC_READ_CMD    0x20
#define KBC_WRITE_CMD   0x60
#define KBC_SELF_TEST   0xAA
#define KBC_CHECK_KBD   0xAB
#define KBC_DISABLE_KBD 0xAD
#define KBC_ENABLE_KBD  0xAE

#define DELAY_US        20000
#define KBC_MAX_RETRIES 5

int mouse_subscribe_int(uint8_t *bit_no);
int mouse_unsubscribe_int();
void (mouse_ih)();
int mouse_disable_data_reporting();

int mouse_enable_data_reporting_custom();
void mouse_sync_bytes();
void mouse_build_packet();

extern int byteIndex;
extern uint8_t byte_read;
extern uint8_t array[3];
extern bool error;
extern struct packet mouse_packet;

#endif


