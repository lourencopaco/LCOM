#include <stdint.h>
#include <stdio.h>

int lcf_set_language(const char *language);
int lcf_start(int argc, char *argv[]);
int lcf_cleanup(void);
void draw_initial_scene(void);
void *vg_init_(uint16_t mode, const void *ctx);
int vg_swap_buffers(void);
int vg_exit_(const void *ctx);

int main(int argc, char *argv[]) {
    lcf_set_language("EN-US");

    if (lcf_start(argc, argv))
        return 1;

    lcf_cleanup();

    return 0;
}

int(proj_main_loop)(int argc, char *argv[]){
    if (vg_init_(0x105, NULL) == NULL) return 1;

    draw_initial_scene();

    if (vg_swap_buffers() != 0) {
        vg_exit_(NULL);
        return 1;
    }

    return vg_exit_(NULL);
}
