#ifndef _LCOM_I8042_H_
#define _LCOM_I8042_H_

#include <lcom/lcf.h>

/** @defgroup i8042 i8042
 * @{
 *
 * Constants for programming the i8042 Keyboard Controller.
 */

/* IRQ lines */

#define KBD_IRQ 1 /**< @brief Keyboard IRQ line */

/* I/O Ports */

#define KBC_OUT_BUF 0x60 /**< @brief Output buffer (data from keyboard) */
#define KBC_IN_BUF  0x60 /**< @brief Input buffer (commands to keyboard) */
#define KBC_ST_REG  0x64 /**< @brief Status register */
#define KBC_CMD_REG 0x64 /**< @brief Command register */

/* Keyboard Commands */

#define KBC_READ_CMD  0x20
#define KBC_WRITE_CMD 0x60

/** @} */

#endif /* _LCOM_I8042_H_ */