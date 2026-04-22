#ifndef _LCOM_PS2_H_
#define _LCOM_PS2_H_

#include <lcom/lcf.h>

#define MOUSE_IRQ 12

#define KBD_STAT_REG       0x64
#define KBD_CTRL_REG       0x64
#define KBD_OUT_BUF        0x60
#define KBD_IN_BUF         0x60

#define KBD_OBF            BIT(0)
#define KBD_IBF            BIT(1)
#define KBD_AUX            BIT(5)
#define KBD_PAR_ERR        BIT(7)
#define KBD_TO_ERR         BIT(6)

#define MOUSE_WRITE_BYTE   0xD4
#define MOUSE_ENABLE_DATA  0xF4
#define MOUSE_DISABLE_DATA 0xF5
#define MOUSE_ACK          0xFA
#define MOUSE_NACK         0xFE
#define MOUSE_ERROR        0xFC

#define MOUSE_LB           BIT(0)
#define MOUSE_RB           BIT(1)
#define MOUSE_MB           BIT(2)
#define MOUSE_FIRST_BYTE   BIT(3)
#define MOUSE_X_SIGN       BIT(4)
#define MOUSE_Y_SIGN       BIT(5)
#define MOUSE_X_OVFL       BIT(6)
#define MOUSE_Y_OVFL       BIT(7)

#endif

