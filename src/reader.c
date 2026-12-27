#include "client.h"
#include <fbink.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int fd, w, h;
    unsigned char *buf, *previous;
    FBInkConfig cfg;
} Screen;

static int paint(const Client *g, void *context) {
    Screen *s = context;
    draw_client(g, s->buf, s->w, s->h);
    // Limit the refresh to the changed band, especially when typing.
    int top = 0, bottom = s->h;
    if (!s->cfg.is_flashing) {
        while (top < bottom && !memcmp(s->buf + top * s->w, s->previous + top * s->w, s->w))
            top++;
        if (top == bottom)
            return 0;
        while (bottom > top + 1 &&
               !memcmp(s->buf + (bottom - 1) * s->w, s->previous + (bottom - 1) * s->w, s->w))
            bottom--;
    }
    int len = (bottom - top) * s->w;
    int rc =
        fbink_print_raw_data(s->fd, s->buf + top * s->w, s->w, bottom - top, len, 0, top, &s->cfg);
    memcpy(s->previous + top * s->w, s->buf + top * s->w, len);
    s->cfg.is_flashing = false;
    return rc;
}

int main(int argc, char **argv) {
    static Client g;
    init_client(&g);
    bool touch = argc == 2 && !strcmp(argv[1], "--touch");
    if (argc > 1 && !touch)
        return 5;
    if (!load_font("assets/Lora.ttf"))
        return 1;
    FBInkConfig cfg = {.is_flashing = true};
    FBInkState state;
    int fd = fbink_open();
    if (fd < 0 || fbink_init(fd, &cfg) < 0)
        return 2;
    fbink_get_state(&cfg, &state);
    int w = state.view_width, h = state.view_height;
    if (w < 320 || h < 320 || w > 4096 || h > 4096)
        return 3;
    unsigned char *buf = malloc(2 * w * h);
    if (!buf)
        return 4;
    Screen screen = {fd, w, h, buf, buf + w * h, cfg};
    FBInkDump original = {0};
    bool restore = touch && fbink_dump(fd, &original) == 0;
    int rc = touch ? touch_loop(&g, w, h, paint, &screen, state.touch_swap_axes,
                                state.touch_mirror_x, state.touch_mirror_y)
                   : paint(&g, &screen);
    fprintf(stderr, "Mindle %dx%d, status %d\n", w, h, rc);
    disconnect_client(&g);
    if (restore) {
        fbink_restore(fd, &cfg, &original);
        fbink_free_dump_data(&original);
    }
    free(buf);
    fbink_close(fd);
    return rc < 0;
}
