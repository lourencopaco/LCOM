#include <lcom/lcf.h>
#include <lcom/lab3.h>
#include <stdbool.h>
#include <stdint.h>

#include "keyboard.h"



#ifdef LAB3
#define SYS_INB_COUNT sys_inb_counter
#else
#define SYS_INB_COUNT 0
#endif


#ifdef LAB3
static uint32_t sys_inb_counter = 0;

static inline int counted_sys_inb(port_t port, uint32_t *val) {
  sys_inb_counter++;
  return sys_inb(port, val);
}
#define sys_inb counted_sys_inb
#endif

int main(int argc, char *argv[]) {
  lcf_set_language("EN-US");
  lcf_trace_calls("/home/lcom/labs/lab3/trace.txt");
  lcf_log_output("/home/lcom/labs/lab3/output.txt");

  if (lcf_start(argc, argv))
    return 1;

  lcf_cleanup();
  return 0;
}

int(kbd_test_scan)() {
  int ipc_status, r;
  message msg;
  uint8_t scancode;
  bool full;
  bool two_byte = false;
  uint8_t bytes[2];
  uint8_t size;

  uint8_t cmd_byte;
  if (kbc_read_cmd_byte(&cmd_byte) != 0)
    return 1;

  cmd_byte &= ~KBC_CMD_INT;
  if (kbc_write_cmd_byte(cmd_byte) != 0)
    return 1;

  int kbd_irq_set = 0;
  if (sys_irqsetpolicy(1, IRQ_REENABLE | IRQ_EXCLUSIVE, &kbd_irq_set) != OK)
    return 1;

  cmd_byte |= KBC_CMD_INT;
  if (kbc_write_cmd_byte(cmd_byte) != 0)
    return 1;

  while (true) {
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) {
      printf("driver_receive failed (%d)\n", r);
      continue;
    }

    if (is_ipc_notify(ipc_status)) {
      switch (_ENDPOINT_P(msg.m_source)) {
        case HARDWARE:
          if (msg.m_notify.interrupts & BIT(kbd_irq_set)) {
            if (kbc_read_scancode(&scancode, &full) != 0 || !full)
              break;

            if (two_byte) {
              bytes[1] = scancode;
              size = 2;
              two_byte = false;
            } else if (scancode == SCANCODE_TWO_BYTE) {
              bytes[0] = scancode;
              two_byte = true;
              break;
            } else {
              bytes[0] = scancode;
              size = 1;
            }

            kbd_print_scancode(!(scancode & BIT(7)), size, bytes);

            if (size == 1 && bytes[0] == ESC_BREAK_CODE)
              goto cleanup_scan;
          }
          break;
        default:
          break;
      }
    }
  }

cleanup_scan:
  if (sys_irqrmpolicy(&kbd_irq_set) != OK)
    return 1;

  kbd_print_no_sysinb(0);
  return 0;
}


int(kbd_test_poll)() {
  uint8_t scancode;
  bool full;
  bool two_byte = false;
  uint8_t bytes[2];
  uint8_t size;

  if (kbc_issue_cmd(KBC_DISABLE_KBD) != 0)
    return 1;

  uint8_t cmd_byte;
  if (kbc_read_cmd_byte(&cmd_byte) != 0)
    return 1;

  cmd_byte &= ~KBC_CMD_INT;
  if (kbc_write_cmd_byte(cmd_byte) != 0)
    return 1;

  if (kbc_issue_cmd(KBC_ENABLE_KBD) != 0)
    return 1;

#ifdef LAB3
  sys_inb_counter = 0;
#endif

  while (true) {
    if (kbc_read_scancode(&scancode, &full) != 0) {
      tickdelay(micros_to_ticks(DELAY_US));
      continue;
    }

    if (!full) {
      tickdelay(micros_to_ticks(DELAY_US));
      continue;
    }

    if (two_byte) {
      bytes[1] = scancode;
      size = 2;
      two_byte = false;
    } else if (scancode == SCANCODE_TWO_BYTE) {
      bytes[0] = scancode;
      two_byte = true;
      continue;
    } else {
      bytes[0] = scancode;
      size = 1;
    }

    kbd_print_scancode(!(scancode & BIT(7)), size, bytes);

    if (size == 1 && bytes[0] == ESC_BREAK_CODE)
      break;
  }

  cmd_byte |= KBC_CMD_INT;
  if (kbc_write_cmd_byte(cmd_byte) != 0)
    return 1;

  kbd_print_no_sysinb(SYS_INB_COUNT);

  return 0;
}
int(kbd_test_timed_scan)(uint8_t n) {
  int ipc_status, r;
  message msg;
  uint8_t scancode;
  bool full;
  bool two_byte = false;
  uint8_t bytes[2];
  uint8_t size;
  uint32_t seconds_elapsed = 0;
  uint32_t timer_counter = 0;

  uint8_t cmd_byte;
  if (kbc_read_cmd_byte(&cmd_byte) != 0)
    return 1;

  cmd_byte &= ~KBC_CMD_INT;
  if (kbc_write_cmd_byte(cmd_byte) != 0)
    return 1;

  int kbd_irq_set = 0;
  if (sys_irqsetpolicy(1, IRQ_REENABLE | IRQ_EXCLUSIVE, &kbd_irq_set) != OK)
    return 1;

  int timer_irq_set = 0;
  if (sys_irqsetpolicy(0, IRQ_REENABLE, &timer_irq_set) != OK) {
    sys_irqrmpolicy(&kbd_irq_set);
    return 1;
  }

  cmd_byte |= KBC_CMD_INT;
  if (kbc_write_cmd_byte(cmd_byte) != 0)
    return 1;

  while (true) {
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) {
      printf("driver_receive failed (%d)\n", r);
      continue;
    }

    if (is_ipc_notify(ipc_status)) {
      switch (_ENDPOINT_P(msg.m_source)) {
        case HARDWARE:
          if (msg.m_notify.interrupts & BIT(timer_irq_set)) {
            timer_int_handler();
            timer_counter++;
            if (timer_counter >= (uint32_t) TIMER_FREQ) {
              seconds_elapsed++;
              timer_counter = 0;
              if (seconds_elapsed >= n)
                goto cleanup_timed;
            }
          }

          if (msg.m_notify.interrupts & BIT(kbd_irq_set)) {
            if (kbc_read_scancode(&scancode, &full) != 0 || !full)
              break;

            timer_counter = 0;
            seconds_elapsed = 0;

            if (two_byte) {
              bytes[1] = scancode;
              size = 2;
              two_byte = false;
            } else if (scancode == SCANCODE_TWO_BYTE) {
              bytes[0] = scancode;
              two_byte = true;
              break;
            } else {
              bytes[0] = scancode;
              size = 1;
            }

            kbd_print_scancode(!(scancode & BIT(7)), size, bytes);

            if (size == 1 && bytes[0] == ESC_BREAK_CODE)
              goto cleanup_timed;
          }
          break;

        default:
          break;
      }
    }
  }

cleanup_timed:
  sys_irqrmpolicy(&kbd_irq_set);
  sys_irqrmpolicy(&timer_irq_set);
  kbd_print_no_sysinb(0);
  return 0;
}


