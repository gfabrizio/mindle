#include "client.h"
#include <SDL.h>
#include <assert.h>
#include <string.h>

static int paint(SDL_Window *window, const Client *g, const char *snapshot) {
    SDL_Surface *dst = SDL_GetWindowSurface(window);
    if (!dst)
        return -1;
    int w = dst->w, h = dst->h;
    unsigned char *buf = malloc(w * h);
    if (!buf)
        return -1;
    draw_client(g, buf, w, h);
    SDL_Surface *src = SDL_CreateRGBSurfaceFrom(buf, w, h, 8, w, 0, 0, 0, 0);
    if (!src) {
        free(buf);
        return -1;
    }
    SDL_Color palette[256];
    for (int i = 0; i < 256; i++)
        palette[i] = (SDL_Color){i, i, i, 255};
    int rc = SDL_SetPaletteColors(src->format->palette, palette, 0, 256);
    if (!rc)
        rc = SDL_BlitSurface(src, NULL, dst, NULL);
    if (!rc)
        rc = SDL_UpdateWindowSurface(window);
    if (!rc && snapshot)
        rc = SDL_SaveBMP(dst, snapshot);
    SDL_FreeSurface(src);
    free(buf);
    return rc;
}

int main(int argc, char **argv) {
    bool testing = argc == 2 && !strcmp(argv[1], "--test");
    if (!load_font("assets/Lora.ttf")) {
        fprintf(stderr, "Could not load bundled fonts\n");
        return 1;
    }
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
        goto error;
    SDL_Window *win = SDL_CreateWindow("Mindle", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       600, 800, testing ? SDL_WINDOW_HIDDEN : 0);
    if (!win)
        goto error;
    static Client c;
    init_client(&c);
    if (argc == 3 && !strcmp(argv[1], "--connect")) {
        if (!endpoint(&c, argv[2]))
            return 2;
        connect_client(&c);
    }
    if (paint(win, &c, testing ? "build/preview.bmp" : NULL))
        goto error;
    if (testing) {
        press(&c, EDIT_SERVER);
        if (paint(win, &c, "build/keyboard.bmp"))
            goto error;
    }
    SDL_StopTextInput();
    bool typing = false;
    while (!testing && !c.quit) {
        if (typing != !c.home) {
            typing = !c.home;
            if (typing)
                SDL_StartTextInput();
            else
                SDL_StopTextInput();
        }
        SDL_Event e;
        int key = -1;
        bool redraw = false;
        if (SDL_WaitEventTimeout(&e, 50)) {
            if (e.type == SDL_QUIT)
                break;
            if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_EXPOSED)
                redraw = true;
            if (e.type == SDL_MOUSEBUTTONDOWN && e.button.button == SDL_BUTTON_LEFT)
                key = control(&c, e.button.x, e.button.y, 600, 800);
            if (e.type == SDL_MOUSEWHEEL && !c.home)
                key = e.wheel.y > 0 ? PAGE_UP : PAGE_DOWN;
            if (e.type == SDL_TEXTINPUT && !c.home) {
                edit(&c, e.text.text);
                redraw = true;
            }
            if (e.type == SDL_KEYDOWN) {
                SDL_Keycode k = e.key.keysym.sym;
                if (k == SDLK_ESCAPE)
                    key = c.keyboard ? TOGGLE : QUIT;
                else if (c.home) {
                    if (k == SDLK_RETURN && !e.key.repeat)
                        key = CONNECT;
                } else if (!e.key.repeat || k == SDLK_BACKSPACE)
                    switch (k) {
                    case SDLK_UP:
                        key = PREVIOUS;
                        break;
                    case SDLK_DOWN:
                        key = NEXT;
                        break;
                    case SDLK_RETURN:
                        key = ENTER;
                        break;
                    case SDLK_BACKSPACE:
                        key = ERASE;
                        break;
                    case SDLK_PAGEUP:
                        key = PAGE_UP;
                        break;
                    case SDLK_PAGEDOWN:
                        key = PAGE_DOWN;
                        break;
                    case SDLK_END:
                        key = END;
                        break;
                    }
            }
        }
        press(&c, key);
        if ((pump(&c) || redraw || key >= 0) && paint(win, &c, NULL))
            goto error;
    }
    disconnect_client(&c);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
error:
    fprintf(stderr, "SDL: %s\n", SDL_GetError());
    SDL_Quit();
    return 1;
}
