#pragma once
#include "mindle.h"
#include <stddef.h>
#include <stdint.h>
#define COLS 80
#define ROWS 512
#define INPUT 256
#define HISTORY 32
enum Status { OFFLINE, CONNECTING, ONLINE };
enum Key {
    QUIT = 256,
    SHORTCUTS,
    HOME,
    CONNECT,
    EDIT_SERVER,
    PAGE_UP,
    PAGE_DOWN,
    END,
    PREVIOUS,
    NEXT,
    MASK,
    TOGGLE,
    SHIFT,
    SYMBOLS,
    ERASE,
    CLEAR_INPUT,
    ENTER,
    ACCENTS,
    WIDTH
};
typedef struct {
    uint32_t rows[ROWS][COLS];
    unsigned head, count, col, scroll;
    unsigned ansi, utf_left, utf, minimum;
} Terminal;
typedef struct {
    unsigned state, option, sub, sublen;
    bool echo, naws, type;
    unsigned char pending[4096];
    size_t used;
} Telnet;
typedef struct {
    bool wide, home, editing, shortcuts, keyboard, shift, symbols, accents, secret, quit;
    char input[INPUT], history[HISTORY][INPUT], draft[INPUT], host[128], port[6];
    int saved, cursor, fd;
    enum Status status;
    struct Connection *job;
    Terminal term;
    Telnet net;
} Client;
void init_client(Client *c);
bool endpoint(Client *c, const char *address);
void connect_client(Client *c);
void disconnect_client(Client *c);
bool pump(Client *c);
void receive(Client *c, const unsigned char *bytes, size_t n);
void append(Terminal *t, const char *text);
void edit(Client *c, const char *text);
void press(Client *c, int key);
int control(const Client *c, int x, int y, int w, int h);
void draw_client(const Client *c, unsigned char *pixels, int w, int h);
int touch_loop(Client *c, int w, int h, int (*paint)(const Client *, void *), void *context,
               bool swap, bool flip_x, bool flip_y);
