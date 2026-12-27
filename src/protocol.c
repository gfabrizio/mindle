#include "client.h"
#include <string.h>

static void newline(Terminal *t) {
    t->head = (t->head + 1) % ROWS;
    if (t->count < ROWS - 1)
        t->count++;
    if (t->scroll && t->scroll < t->count)
        t->scroll++;
    t->col = 0;
    memset(t->rows[t->head], 0, sizeof t->rows[0]);
}

static void glyph(Terminal *t, unsigned u) {
    if (t->col == COLS)
        newline(t);
    t->rows[t->head][t->col++] = u;
}

// Keep decoder state across reads. Strip CSI and OSC, including fragmented sequences.
static void decode(Terminal *t, unsigned b) {
    if (t->utf_left) {
        if ((b & 192) == 128) {
            t->utf = (t->utf << 6) | (b & 63);
            if (--t->utf_left == 0) {
                unsigned u = t->utf;
                glyph(t, u < t->minimum || u > 0x10ffff || (u >= 0xd800 && u <= 0xdfff) ? '?' : u);
            }
            return;
        }
        t->utf_left = 0;
        glyph(t, '?');
    }
    if (t->ansi) {
        switch (t->ansi) {
        case 1:
            t->ansi = b == '[' ? 2 : b == ']' ? 3 : 0;
            break;
        case 2:
            if (b >= 64 && b <= 126)
                t->ansi = 0;
            break;
        case 3:
            if (b == 7)
                t->ansi = 0;
            else if (b == 27)
                t->ansi = 4;
            break;
        case 4:
            t->ansi = b == '\\' ? 0 : 3;
            break;
        }
        return;
    }
    if (b == 27)
        t->ansi = 1;
    else if (b == '\n')
        newline(t);
    else if (b == 8 && t->col)
        t->rows[t->head][--t->col] = 0;
    else if (b == '\t') {
        unsigned spaces = 4 - t->col % 4;
        while (spaces--)
            glyph(t, ' ');
    } else if (b >= 32 && b < 127)
        glyph(t, b);
    else if (b >= 194 && b <= 244) {
        t->utf_left = b < 224 ? 1 : b < 240 ? 2 : 3;
        t->minimum = b < 224 ? 128 : b < 240 ? 2048 : 65536;
        t->utf = b & (63 >> t->utf_left);
    } else if (b >= 128)
        glyph(t, '?');
}
void append(Terminal *t, const char *s) {
    while (*s)
        decode(t, (unsigned char)*s++);
}

enum {
    SE = 240,
    SB = 250,
    WILL = 251,
    WONT = 252,
    DO = 253,
    DONT = 254,
    IAC = 255,
    ECHO = 1,
    SGA = 3,
    TTYPE = 24,
    NAWS = 31
};
enum { DATA, COMMAND, OPTION, SUBOPTION, SUBDATA, SUBIAC };
static void queue(Telnet *p, const unsigned char *bytes, size_t n) {
    if (n <= sizeof p->pending - p->used) {
        memcpy(p->pending + p->used, bytes, n);
        p->used += n;
    }
}
static void negotiate(Telnet *p, unsigned char opt) {
    bool remote = p->option == WILL || p->option == WONT;
    bool enabled = p->option == WILL || p->option == DO;
    bool accept =
        remote ? (opt == ECHO || opt == SGA) : (opt == TTYPE || opt == NAWS || opt == SGA);
    if (remote && opt == ECHO)
        p->echo = enabled;
    if (!remote && opt == TTYPE)
        p->type = enabled;
    if (!remote && opt == NAWS)
        p->naws = enabled;
    if (!enabled)
        return;
    unsigned char reply[] = {IAC, remote ? (accept ? DO : DONT) : (accept ? WILL : WONT), opt};
    queue(p, reply, sizeof reply);
    if (!remote && opt == NAWS) {
        unsigned char size[] = {IAC, SB, NAWS, 0, COLS, 0, 14, IAC, SE};
        queue(p, size, sizeof size);
    }
}
void receive(Client *c, const unsigned char *bytes, size_t n) {
    Telnet *p = &c->net;
    for (size_t i = 0; i < n; i++) {
        unsigned char b = bytes[i];
        switch (p->state) {
        case DATA:
            if (b == IAC)
                p->state = COMMAND;
            else
                decode(&c->term, b);
            break;
        case COMMAND:
            if (b >= WILL && b <= DONT) {
                p->option = b;
                p->state = OPTION;
            } else if (b == SB)
                p->state = SUBOPTION;
            else {
                if (b == IAC)
                    decode(&c->term, b);
                p->state = DATA;
            }
            break;
        case OPTION:
            negotiate(p, b);
            if (p->echo && c->input[0])
                c->secret = true;
            p->state = DATA;
            break;
        case SUBOPTION:
            p->sub = b;
            p->sublen = 0;
            p->state = SUBDATA;
            break;
        case SUBDATA:
            if (b == IAC)
                p->state = SUBIAC;
            else if (p->sublen++ || b != 1)
                p->sub = 0;
            break;
        case SUBIAC:
            if (b == SE) {
                if (p->type && p->sub == TTYPE && p->sublen == 1) {
                    unsigned char name[] = {IAC, SB,  TTYPE, 0,   'M', 'I',
                                            'N', 'D', 'L',   'E', IAC, SE};
                    queue(p, name, sizeof name);
                }
                p->state = DATA;
            } else {
                p->sub = 0;
                p->state = SUBDATA;
            }
            break;
        }
    }
}
