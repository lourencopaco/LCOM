#include <lcom/lcf.h>

#include <lcom/lab3.h>

#include <stdbool.h>
#include <stdint.h>
#include "keyboard.h"
#include "i8254.h"

extern int timer_counter;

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

  uint8_t irq_set;        //will store the interrupt bit mask
  uint8_t bytes[2];       //array to store scancode (1 or 2 bytes)
  uint8_t size = 0;       //number of bytes in current scancode
  bool done = false;      //loop control (ends when ESC is released)

  //subscribe keyboard interrupts
  if (kbd_subscribe_int(&irq_set) != 0)
    return 1;

  // convert hook_id into bit mask
  irq_set = BIT(irq_set);

  //loops until ESC break code is deteted
  while (!done) {
    
    /* Get a request message. */
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0) {
        printf("driver_receive failed: %d\n", r);
        continue;
    }

    if (is_ipc_notify(ipc_status)) { /* if message is notification */
        switch (_ENDPOINT_P(msg.m_source)) {

            case HARDWARE: /* hardware interrupt notification */
                if (msg.m_notify.interrupts & irq_set) {

                    kbc_ih();

                    if (!scancode_ready) continue;  // ignore if we have no new scancode
                    scancode_ready = false;

                    //if it's the first byte of a 2byte scancode (0xE0)
                    if (scancode_byte == SCANCODE_TWO_BYTE){
                      bytes[0] = scancode_byte;
                      size=1;
                      continue;
                    }
                    
                    //if it's 2 bytes, this is the second byte
                    if (size == 1){
                      bytes[1] = scancode_byte;
                      size = 2;
                    }
                    // single byte scancode
                    else{ 
                      bytes[0] = scancode_byte;
                      size = 1;
                    }
                    // get last byte
                    uint8_t last = bytes[size -1];
                    
                    //!(last &BIT(7)) checks if it's make or break code
                    kbd_print_scancode(!(last & BIT(7)), size, bytes);

                    //leave loop if ESC break code
                    if(last == ESC_BREAK_CODE) done = true;
                    
                    size = 0;
                    }

                    break;

                  default:
                    break; /* no other notifications expected: do nothing */

            }
        }
    }

  kbd_unsubscribe_int(); //unsubscribe keyboard interrupt
  return 0;
}

int(kbd_test_poll)() {
  uint8_t byte;     
  uint8_t bytes[2]; //scancode can be 1 or 2 bytes
  uint8_t size = 0; //num byte of the scan code (again between 1 or 2)
  bool two_byte;
  bool done = false;

  while(!done){

    if (kbc_read_scancode(&byte) != 0) continue;  // read a byte from KBC
                                                  // if it goes wrong, try again (polling)

    if (byte == SCANCODE_TWO_BYTE){ //check if it has prefix 0xE0
      two_byte = true;              
      bytes[0] = scancode_byte;
      size=1;
      continue;
    }

    if (two_byte){                  //if it's 2 bytes, go here
      bytes[1] = byte;
      size = 2;
      two_byte = false;
    }
    else{                           //if not, here
      bytes[0] = byte;
      size = 1;
    }

    uint8_t last = bytes[size - 1]; //get last byte, to determine their make/break scancode

    kbd_print_scancode(!(last & BIT(7)), size, bytes); //'!(last & BIT(7))'checks if it's make (0) or break (1)

    if(last == ESC_BREAK_CODE) done = true; //exit if equal to 0x81
    
  }

  kbc_enable_interrupts();
  return 0;
}

int(kbd_test_timed_scan)(uint8_t n) {
  int ipc_status, r;
  message msg;

  uint8_t kbd_irq, timer_irq;

  if (kbd_subscribe_int(&kbd_irq) != 0) return 1;
  if (timer_subscribe_int(&timer_irq) != 0) return 1;

  kbd_irq = BIT(kbd_irq);
  timer_irq = BIT(timer_irq);

  uint8_t bytes[2];
  uint8_t size = 0;

  bool done = false;

  while (!done) {
    if ((r = driver_receive(ANY, &msg, &ipc_status)) != 0){
      printf("The driver_receive has failed: %d\n", r);
      continue;
    }

    if (is_ipc_notify(ipc_status)){

      switch (_ENDPOINT_P(msg.m_source)){

        case HARDWARE: /* hardware interrupt notification */
          if (msg.m_notify.interrupts & kbd_irq) { //Keyboard Interrupt

            kbc_ih();

            if (!scancode_ready) continue;  // ignore if we have no new scancode
            scancode_ready = false;

            //if it's the first byte of a 2byte scancode (0xE0)
            if (scancode_byte == SCANCODE_TWO_BYTE){
              bytes[0] = scancode_byte;
              size=1;
              continue;
            }
                      
            //if it's 2 bytes, this is the second byte
            if (size == 1){
              bytes[1] = scancode_byte;
              size = 2;
            }
            // single byte scancode
            else{ 
              bytes[0] = scancode_byte;
              size = 1;
            }
            // get last byte
            uint8_t last = bytes[size -1];
                      
            //!(last &BIT(7)) checks if it's make or break code
            kbd_print_scancode(!(last & BIT(7)), size, bytes);

            timer_counter = 0;


            //leave loop if ESC break code
            if(last == ESC_BREAK_CODE) done = true;

            size = 0;
                    
          }
          // Timer interrupt
          if (msg.m_notify.interrupts & timer_irq){
            timer_int_handler();

            if (timer_counter >= n*60) done = true;

          }

          break;

      }
    }
  }

  timer_unsubscribe_int();
  kbd_unsubscribe_int();

  return 0;
}
