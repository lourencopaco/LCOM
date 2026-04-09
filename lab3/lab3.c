#include <lcom/lcf.h>
#include <lcom/lab3.h>
#include <stdbool.h>
#include <stdint.h>

#include "keyboard.h"

int main(int argc, char *argv[]) {
  lcf_set_language("EN-US");
  lcf_trace_calls("/home/lcom/labs/lab3/trace.txt");
  lcf_log_output("/home/lcom/labs/lab3/output.txt");

  if (lcf_start(argc, argv))
    return 1;

  lcf_cleanup();
  return 0;
}

/* -----------------------------------------------------------------------
 * kbd_test_scan  — interrupt-driven scancode reading
 *
 * Subscribes keyboard interrupts, loops printing scancodes until ESC
 * break code (0x81) is received, then unsubscribes.
 * ----------------------------------------------------------------------- */
int(kbd_test_scan)() {
  int ipc_status, r;
  message msg;
  uint8_t scancode;
  bool full;
  bool two_byte = false;        /* true while processing a 2-byte scancode */
  uint8_t bytes[2];             /* buffer for a complete scancode */
  uint8_t size;                 /* number of bytes in current scancode */

  /* --- Disable KBD interrupts so we can safely use KBC commands --- */
  uint8_t cmd_byte;
  if (kbc_read_cmd_byte(&cmd_byte) != 0) {
    printf("kbd_test_scan: failed to read KBC command byte\n");
    return 1;
  }
  /* Clear INT bit (bit 0) to disable keyboard interrupts */
  cmd_byte &= ~KBC_CMD_INT;
  if (kbc_write_cmd_byte(cmd_byte) != 0) {
    printf("kbd_test_scan: failed to write KBC command byte\n");
    return 1;
  }

  /* Subscribe keyboard interrupts via LCF */
  int kbd_irq_set = 0;
  if (sys_irqsetpolicy(1 /*KBD_IRQ*/, IRQ_REENABLE | IRQ_EXCLUSIVE,
                       &kbd_irq_set) != OK) {
    printf("kbd_test_scan: sys_irqsetpolicy failed\n");
    return 1;
  }

  /* Re-enable KBD interrupts now that we have the policy set */
  cmd_byte |= KBC_CMD_INT;
  if (kbc_write_cmd_byte(cmd_byte) != 0) {
    printf("kbd_test_scan: failed to re-enable KBC interrupts\n");
    return 1;
  }

  /* Main loop */
  while (true) {
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) {
      printf("kbd_test_scan: driver_receive failed (%d)\n", r);
      continue;
    }

    if (is_ipc_notify(ipc_status)) {
      switch (_ENDPOINT_P(msg.m_source)) {
        case HARDWARE:
          if (msg.m_notify.interrupts & BIT(kbd_irq_set)) {
            /* Read scancode from output buffer */
            if (kbc_read_scancode(&scancode, &full) != 0 || !full)
              break;

            if (two_byte) {
              /* Second byte of a 2-byte scancode */
              bytes[1] = scancode;
              size = 2;
              two_byte = false;
            } else if (scancode == SCANCODE_TWO_BYTE) {
              /* First byte of a 2-byte scancode — wait for next byte */
              bytes[0] = scancode;
              two_byte = true;
              break; /* do not print yet */
            } else {
              bytes[0] = scancode;
              size = 1;
            }

            /* Print the complete scancode */
            kbd_print_scancode(!(scancode & BIT(7)), size, bytes);

            /* Exit on ESC break code */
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
  /* Unsubscribe interrupts */
  if (sys_irqrmpolicy(&kbd_irq_set) != OK) {
    printf("kbd_test_scan: sys_irqrmpolicy failed\n");
    return 1;
  }

  kbd_print_no_sysinb(0); /* print sys_inb call count — always 0 for IH */
  return 0;
}

/* -----------------------------------------------------------------------
 * kbd_test_poll  — polling-based scancode reading
 *
 * Disables KBD interrupts, polls the Output Buffer in a tight loop,
 * prints scancodes until ESC break code (0x81), then restores state.
 * ----------------------------------------------------------------------- */
int(kbd_test_poll)() {
  uint8_t scancode;
  bool full;
  bool two_byte = false;
  uint8_t bytes[2];
  uint8_t size;

  /* Disable KBD interface to prevent scancodes arriving during commands */
  if (kbc_issue_cmd(KBC_DISABLE_KBD) != 0) {
    printf("kbd_test_poll: failed to disable KBD interface\n");
    return 1;
  }

  /* Read and modify Command Byte: disable keyboard interrupts */
  uint8_t cmd_byte;
  if (kbc_read_cmd_byte(&cmd_byte) != 0) {
    printf("kbd_test_poll: failed to read command byte\n");
    return 1;
  }
  cmd_byte &= ~KBC_CMD_INT; /* clear INT bit */
  if (kbc_write_cmd_byte(cmd_byte) != 0) {
    printf("kbd_test_poll: failed to write command byte\n");
    return 1;
  }

  /* Re-enable KBD interface so we can receive scancodes */
  if (kbc_issue_cmd(KBC_ENABLE_KBD) != 0) {
    printf("kbd_test_poll: failed to re-enable KBD interface\n");
    return 1;
  }

  /* Polling loop */
  while (true) {
    if (kbc_read_scancode(&scancode, &full) != 0) {
      /* Error reading — small delay and retry */
      tickdelay(micros_to_ticks(DELAY_US));
      continue;
    }

    if (!full) {
      /* Nothing in the output buffer yet */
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

  /* Restore KBD interrupts */
  cmd_byte |= KBC_CMD_INT;
  if (kbc_write_cmd_byte(cmd_byte) != 0) {
    printf("kbd_test_poll: failed to restore command byte\n");
    return 1;
  }

  kbd_print_no_sysinb(0); /* LCF tracks sys_inb calls internally */
  return 0;
}

/* -----------------------------------------------------------------------
 * kbd_test_timed_scan  — interrupt-driven, exits after n seconds of
 *                         no key press OR on ESC break code.
 * ----------------------------------------------------------------------- */
int(kbd_test_timed_scan)(uint8_t n) {
  int ipc_status, r;
  message msg;
  uint8_t scancode;
  bool full;
  bool two_byte = false;
  uint8_t bytes[2];
  uint8_t size;
  uint32_t seconds_elapsed = 0;

  /* Disable KBD interrupts before fiddling with Command Byte */
  uint8_t cmd_byte;
  if (kbc_read_cmd_byte(&cmd_byte) != 0) {
    printf("kbd_test_timed_scan: failed to read KBC command byte\n");
    return 1;
  }
  cmd_byte &= ~KBC_CMD_INT;
  if (kbc_write_cmd_byte(cmd_byte) != 0) {
    printf("kbd_test_timed_scan: failed to write KBC command byte\n");
    return 1;
  }

  /* Subscribe keyboard interrupts */
  int kbd_irq_set = 0;
  if (sys_irqsetpolicy(1 /*KBD_IRQ*/, IRQ_REENABLE | IRQ_EXCLUSIVE,
                       &kbd_irq_set) != OK) {
    printf("kbd_test_timed_scan: sys_irqsetpolicy failed\n");
    return 1;
  }

  /* Subscribe timer interrupts (IRQ 0) */
  int timer_irq_set = 0;
  if (sys_irqsetpolicy(0 /*TIMER_IRQ*/, IRQ_REENABLE,
                       &timer_irq_set) != OK) {
    printf("kbd_test_timed_scan: timer irqsetpolicy failed\n");
    sys_irqrmpolicy(&kbd_irq_set);
    return 1;
  }

  /* Re-enable KBD interrupts */
  cmd_byte |= KBC_CMD_INT;
  if (kbc_write_cmd_byte(cmd_byte) != 0) {
    printf("kbd_test_timed_scan: failed to re-enable KBC interrupts\n");
    return 1;
  }

  uint32_t timer_counter = 0; /* counts timer ticks — timer runs at 60 Hz */

  /* Main loop */
  while (true) {
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) {
      printf("kbd_test_timed_scan: driver_receive failed (%d)\n", r);
      continue;
    }

    if (is_ipc_notify(ipc_status)) {
      switch (_ENDPOINT_P(msg.m_source)) {
        case HARDWARE:
          /* --- Timer interrupt --- */
          if (msg.m_notify.interrupts & BIT(timer_irq_set)) {
            timer_counter++;
            if (timer_counter % 60 == 0) { /* 60 ticks ≈ 1 second */
              seconds_elapsed++;
              if (seconds_elapsed >= n)
                goto cleanup_timed;
            }
          }

          /* --- Keyboard interrupt --- */
          if (msg.m_notify.interrupts & BIT(kbd_irq_set)) {
            if (kbc_read_scancode(&scancode, &full) != 0 || !full)
              break;

            /* Reset inactivity timer on any key event */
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