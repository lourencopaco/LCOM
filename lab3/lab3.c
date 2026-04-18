#include <lcom/lcf.h>
#include "i8042.h"
#include "keyboard.h"
#include "timer.h"

// Declaração de variáveis que vêm de outros ficheiros (.c)
extern uint8_t scancode_byte;
extern uint32_t timer_counter; 
#ifdef LAB3
extern uint32_t sys_inb_counter;
#endif

int main(int argc, char *argv[]) {
  lcf_set_language("EN-US");
  lcf_trace_calls("/home/lcom/labs/lab3/trace.txt");
  lcf_log_output("/home/lcom/labs/lab3/output.txt");

  if (lcf_start(argc, argv)) return 1;
  lcf_cleanup();
  return 0;
}

/**
 * EXERCÍCIO 1: Scan por Interrupções
 */
int (kbd_test_scan)() {
  uint8_t bit_no;
  if (kbd_subscribe_int(&bit_no) != 0) return 1;

  int r, ipc_status;
  message msg;
  uint32_t irq_set = BIT(bit_no);
  uint8_t bytes[2];
  int size = 0;
  bool done = false;

  while (!done) {
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) continue;
    if (is_ipc_notify(ipc_status)) {
      switch (_ENDPOINT_P(msg.m_source)) {
        case HARDWARE:
          if (msg.m_notify.interrupts & irq_set) {
            kbc_ih();
            if (scancode_byte == 0) continue;

            bytes[size++] = scancode_byte;
            if (scancode_byte == FIRST_BYTE) continue;

            kbd_print_scancode(!(scancode_byte & BIT(7)), size, bytes);
            if (scancode_byte == ESC_BREAK) done = true;
            size = 0;
          }
          break;
      }
    }
  }
  return kbd_unsubscribe_int();
}

/**
 * EXERCÍCIO 2: Scan por Polling
 */
int (kbd_test_poll)() {
  uint8_t bytes[2];
  int size = 0;

#ifdef LAB3
  sys_inb_counter = 0;
#endif

  scancode_byte = 0; // Reset inicial

  while (scancode_byte != ESC_BREAK) {
    kbc_ih();

    if (scancode_byte == 0) {
      tickdelay(micros_to_ticks(DELAY_US));
      continue;
    }

    bytes[size++] = scancode_byte;
    if (scancode_byte == FIRST_BYTE) continue;

    kbd_print_scancode(!(scancode_byte & BIT(7)), size, bytes);
    
    if (scancode_byte == ESC_BREAK) break;

    size = 0;
    scancode_byte = 0;
    tickdelay(micros_to_ticks(DELAY_US));
  }

  return kbc_restore_interrupts();
}

/**
 * EXERCÍCIO 3: Timed Scan (Teclado + Timer)
 */
int (kbd_test_timed_scan)(uint8_t n) {
  uint8_t kbd_bit, timer_bit;
  uint8_t bytes[2];
  int size = 0;
  bool done = false;

  // 1. Subscrever ambos
  if (kbd_subscribe_int(&kbd_bit) != 0) return 1;
  if (timer_subscribe_int(&timer_bit) != 0) return 1;

  uint32_t kbd_irq = BIT(kbd_bit);
  uint32_t timer_irq = BIT(timer_bit);
  int r, ipc_status;
  message msg;

  // 2. Inicializar contadores
  uint32_t max_ticks = (uint32_t)n * 60; 
  timer_counter = 0; 
  scancode_byte = 0;

  // 3. Loop principal
  while (!done && (timer_counter < max_ticks)) {
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) continue;

    if (is_ipc_notify(ipc_status)) {
      switch (_ENDPOINT_P(msg.m_source)) {
        case HARDWARE:
          // Interrupção do Teclado
          if (msg.m_notify.interrupts & kbd_irq) {
            kbc_ih();
            if (scancode_byte != 0) {
              timer_counter = 0; // Reset do tempo porque houve atividade

              bytes[size++] = scancode_byte;
              if (scancode_byte != FIRST_BYTE) {
                kbd_print_scancode(!(scancode_byte & BIT(7)), size, bytes);
                if (scancode_byte == ESC_BREAK) done = true;
                size = 0;
              }
            }
          }

          // Interrupção do Timer
          if (msg.m_notify.interrupts & timer_irq) {
            timer_int_handler();
          }
          break;
      }
    }
  }

  // 4. Limpeza
  kbd_unsubscribe_int();
  timer_unsubscribe_int();

  return 0;
}

