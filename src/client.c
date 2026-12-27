#include "client.h"
#include "../assets/en.inc"
#include <stdio.h>
#include <string.h>
#include <strings.h>

void init_client(Client *c) {
    memset(c, 0, sizeof *c);
    c->fd = -1;
    c->home = true;
    c->wide = true;
}
void edit(Client *c, const char *text) {
    if (c->home)
        return;
    c->keyboard = true;
    c->shortcuts = false;
    size_t len = strlen(c->input);
    if (len + strlen(text) >= INPUT)
        return;
    for (const unsigned char *p = (const unsigned char *)text; *p; p++)
        if (*p < 32 || *p == 127 || *p == 255)
            return;
    if (c->net.echo)
        c->secret = true;
    strcpy(c->input + len, text);
}
static const char *commands[] = {"north", "east", "south", "west", "look", "inventory"};
static void submit(Client *c) {
    char *s = c->input;
    Terminal *t = &c->term;
    bool hidden = c->secret || c->net.echo;
    t->scroll = 0;
    if (c->editing) {
        if (endpoint(c, s))
            connect_client(c);
        else {
            memset(t, 0, sizeof *t);
            append(t, TEXT_INVALID);
        }
        return;
    }
    if (!hidden && (!strncmp(s, "/connect ", 9) || !strcmp(s, "/connect"))) {
        if (!s[8] || !endpoint(c, s + 9)) {
            append(t, "\n" TEXT_INVALID "\n");
            return;
        }
        connect_client(c);
    } else if (!hidden && !strcmp(s, "/reconnect"))
        connect_client(c);
    else if (!hidden && !strcmp(s, "/disconnect"))
        disconnect_client(c);
    else if (!hidden && !strcmp(s, "/clear"))
        memset(t, 0, sizeof *t);
    else if (!hidden && !strcmp(s, "/help"))
        append(t, "\n" TEXT_HELP "\n");
    else if (c->status == CONNECTING || c->status == OFFLINE)
        return;
    else {
        if (c->status == ONLINE) {
            Telnet *p = &c->net;
            size_t n = strlen(s);
            if (n + 2 > sizeof p->pending - p->used) {
                append(t, "\n" TEXT_FULL "\n");
                return;
            }
            memcpy(p->pending + p->used, s, n);
            p->used += n;
            memcpy(p->pending + p->used, "\r\n", 2);
            p->used += 2;
        }
        if (!hidden) {
            if (*s && (!c->saved || strcmp(c->history[0], s))) {
                memmove(c->history + 1, c->history, (HISTORY - 1) * INPUT);
                strcpy(c->history[0], s);
                if (c->saved < HISTORY)
                    c->saved++;
            }
            append(t, "> ");
            append(t, s);
            append(t, "\n");
        }
    }
    c->shift = c->symbols = c->accents = false;
    memset(s, 0, INPUT);
    c->secret = false;
    c->cursor = 0;
}
void press(Client *c, int key) {
    if (key < 0)
        return;
    if (key < ACTIONS) {
        if (c->status == ONLINE && !c->input[0] && !c->secret && !c->net.echo) {
            strcpy(c->input, commands[key]);
            submit(c);
        }
        return;
    }
    switch (key) {
    case QUIT:
        c->quit = true;
        break;
    case SHORTCUTS:
        c->shortcuts = !c->shortcuts;
        c->keyboard = false;
        break;
    case HOME:
        if (c->status == OFFLINE) {
            disconnect_client(c);
            c->home = true;
            c->editing = false;
            memset(&c->term, 0, sizeof c->term);
        }
        break;
    case CONNECT:
        if (c->editing)
            submit(c);
        else if (!c->host[0])
            press(c, EDIT_SERVER);
        else if (c->status == ONLINE || c->status == CONNECTING)
            disconnect_client(c);
        else
            connect_client(c);
        break;
    case EDIT_SERVER:
        if (c->status != ONLINE && c->status != CONNECTING) {
            c->home = false;
            c->keyboard = true;
            memset(&c->term, 0, sizeof c->term);
            append(&c->term, TEXT_SERVER_HINT);
            c->secret = false;
            c->editing = true;
            c->input[0] = 0;
        }
        break;
    case WIDTH:
        c->wide = !c->wide;
        break;
    case PAGE_UP:
        c->term.scroll += c->wide ? 6 : 3;
        if (c->term.scroll > c->term.count)
            c->term.scroll = c->term.count;
        break;
    case PAGE_DOWN:
        c->term.scroll =
            c->term.scroll > (c->wide ? 6u : 3u) ? c->term.scroll - (c->wide ? 6 : 3) : 0;
        break;
    case END:
        c->term.scroll = 0;
        break;
    case MASK:
        if (!c->net.echo)
            c->secret = !c->secret;
        break;
    case PREVIOUS:
    case NEXT:
        if (c->secret || c->net.echo)
            break;
        if (!c->cursor)
            strcpy(c->draft, c->input);
        if (key == PREVIOUS && c->cursor < c->saved)
            c->cursor++;
        if (key == NEXT && c->cursor)
            c->cursor--;
        strcpy(c->input, c->cursor ? c->history[c->cursor - 1] : c->draft);
        break;
    case TOGGLE:
        c->keyboard = !c->keyboard;
        c->shortcuts = false;
        break;
    case SHIFT:
        c->shift = !c->shift;
        break;
    case SYMBOLS:
        c->symbols = !c->symbols;
        c->accents = false;
        break;
    case ACCENTS:
        c->accents = !c->accents;
        c->symbols = false;
        break;
    case CLEAR_INPUT:
        memset(c->input, 0, INPUT);
        c->cursor = 0;
        break;
    case ERASE: {
        size_t n = strlen(c->input);
        if (n) {
            do {
                n--;
            } while (n && (c->input[n] & 192) == 128);
            c->input[n] = 0;
        }
        break;
    }
    case ENTER:
        if (c->home)
            press(c, CONNECT);
        else
            submit(c);
        break;
    default:
        if (key >= 32 && key <= 126) {
            char text[] = {(char)key, 0};
            edit(c, text);
        } else if (key >= 512 && key < 524) {
            const char *p = &TEXT_ACCENTS[2 * (key - 512)];
            char text[] = {p[0], p[1], 0};
            edit(c, text);
        }
        c->shift = false;
        break;
    }
}
