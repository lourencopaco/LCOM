#include "animation.h"
#include "mage.h"
#include "square.h"
#include <lcom/lcf.h>
int main(int argc, char *argv[]) {
  lcf_set_language("EN-US");
  lcf_trace_calls("/home/lcom/labs/THE_GAME/trace.txt");
  lcf_log_output("/home/lcom/labs/THE_GAME/output.txt");

  if (lcf_start(argc, argv))
    return 1;

  lcf_cleanup();
  return 0;
}

int(proj_main_loop)(int argc, char *argv[]) {
  return square_run((xpm_map_t)HPotion_xpm);
}
