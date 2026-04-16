#include <lcom/lcf.h>

#include <lcom/lab3.h>

#include <stdbool.h>
#include <stdint.h>
#include"keyboard.h"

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
  /* To be completed by the students */
  printf("%s is not yet implemented!\n", __func__);

  return 1;
}

int(kbd_test_timed_scan)(uint8_t n) {
  /* To be completed by the students */
  printf("%s is not yet implemented!\n", __func__);

  return 1;
}
