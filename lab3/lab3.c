#include <lcom/lcf.h>

#include <lcom/lab3.h>

#include <stdbool.h>
#include <stdint.h>
#include"keyboard.h"
#include "i8254.h"



#ifdef LAB3
#define SYS_INB_COUNT sys_inb_counter
int (util_sys_inb)(int port, uint8_t *byte); 
#define sys_inb(p, v) ({ \
    sys_inb_counter++; \
    sys_inb(p, v); \
})
#else
#define SYS_INB_COUNT 0
#endif

int main(int argc, char *argv[]) {
  // sets the language of LCF messages (can be either EN-US or PT-PT)
  lcf_set_language("EN-US");

  // enables to log function invocations that are being "wrapped" by LCF
  // [comment this out if you don't want/need it]
  lcf_trace_calls("/home/lcom/labs/lab3/trace.txt");

  // enables to save the output of printf function calls on a file
  // [comment this out if you don't want/need it]
  lcf_log_output("/home/lcom/labs/lab3/output.txt");

  // handles control over to LCF
  // [LCF handles command line arguments and invokes the right function]
  if (lcf_start(argc, argv))
    return 1;

  // LCF clean up tasks
  // [must be the last statement before return]
  lcf_cleanup();

  return 0;
}



int(kbd_test_scan)() {
  int ipc_status, r;
  message msg;

  uint8_t irq_set;
  uint8_t bytes[2];
  uint8_t size = 0;
  bool done = false;

  if (kbd_subscribe_int(&irq_set) != 0)
    return 1;

  irq_set = BIT(irq_set);

  while (!done) {

    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) {
        printf("driver_receive failed: %d\n", r);
        continue;
    }

    if (is_ipc_notify(ipc_status)) {
        switch (_ENDPOINT_P(msg.m_source)) {

            case HARDWARE:
                if (msg.m_notify.interrupts & irq_set) {

                    kbc_ih();

                    if (!scancode_ready) continue;
                    scancode_ready = false;

                    if (scancode_byte == SCANCODE_TWO_BYTE){
                      bytes[0] = scancode_byte;
                      size=1;
                      continue;
                    }

                    if (size == 1){
                      bytes[1] = scancode_byte;
                      size = 2;
                    }
                    else{
                      bytes[0] = scancode_byte;
                      size = 1;
                    }

                    uint8_t last = bytes[size -1];

                    kbd_print_scancode(!(last & BIT(7)), size, bytes);

                    if(last == ESC_BREAK_CODE) done = true;

                    size = 0;
                    }

                    break;
            }
        }
    }

  kbd_unsubscribe_int(); 
  return 0;
}

int(kbd_test_poll)() {
  uint8_t scancode;
  bool full;
  bool two_byte = false;
  uint8_t bytes[2];
  uint8_t size;
  uint8_t cmd_byte;

  if (kbc_read_cmd_byte(&cmd_byte) != 0) return 1;
  cmd_byte &= ~KBC_CMD_INT;
  if (kbc_write_cmd_byte(cmd_byte) != 0) return 1;

#ifdef LAB3
  sys_inb_counter = 0;
#endif

  while (true) {
    if (kbc_read_scancode(&scancode, &full) != 0 || !full) {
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

    if (size == 1 && bytes[0] == ESC_BREAK_CODE) break;
  }

  if (kbc_read_cmd_byte(&cmd_byte) == 0) {
    cmd_byte |= KBC_CMD_INT;
    kbc_write_cmd_byte(cmd_byte);
  }

  kbd_print_no_sysinb(SYS_INB_COUNT);
  return 0;
}

int(kbd_test_timed_scan)(uint8_t n) {
  int ipc_status, r;
  message msg;
  uint8_t bytes[2];
  uint8_t size = 0;
  bool two_byte = false;
  
  uint32_t timer_counter = 0; 
  uint8_t kbd_bit, timer_bit;

  if (timer_subscribe_int(&timer_bit) != 0) return 1;
  if (kbd_subscribe_int(&kbd_bit) != 0) {
    timer_unsubscribe_int();
    return 1;
  }

#ifdef LAB3
  sys_inb_counter = 0;
#endif

  while (true) {
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) continue;
    
    if (is_ipc_notify(ipc_status)) {
      switch (_ENDPOINT_P(msg.m_source)) {
        case HARDWARE:
          if (msg.m_notify.interrupts & BIT(timer_bit)) {
            timer_counter++;
            if (timer_counter >= (uint32_t)n * 60) {
              goto cleanup_timed; 
            }
          }

          if (msg.m_notify.interrupts & BIT(kbd_bit)) {
            kbc_ih();
            if (!scancode_ready) continue;
            
            scancode_ready = false;
            timer_counter = 0; 

            if (scancode_byte == SCANCODE_TWO_BYTE) {
              bytes[0] = scancode_byte;
              two_byte = true;
              continue;
            }

            if (two_byte) {
              bytes[1] = scancode_byte;
              size = 2;
              two_byte = false;
            } else {
              bytes[0] = scancode_byte;
              size = 1;
            }

            kbd_print_scancode(!(scancode_byte & BIT(7)), size, bytes);
            
            // Exit if ESC breakcode is detected (required for Tests 1-5)
            if (scancode_byte == ESC_BREAK_CODE) goto cleanup_timed;
          }
          break;
        default: break;
      }
    }
  }

cleanup_timed:
  kbd_unsubscribe_int();
  timer_unsubscribe_int();
  
  kbd_print_no_sysinb(SYS_INB_COUNT);
  return 0;
}
