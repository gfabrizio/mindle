#include "../assets/en.inc"
#include "client.h"
#include "../assets/logo.inc"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

// Single monochrome canvas shared by SDL and FBInk.
static stbtt_fontinfo font, mono;
static unsigned char mono_data[1024 * 1024];
static unsigned char font_data[1024 * 1024], *canvas;
static int W, H;
bool load_font(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f)
        return false;
    size_t n = fread(font_data, 1, sizeof font_data, f);
    fclose(f);
    if (!n || n == sizeof font_data || !stbtt_InitFont(&font, font_data, 0))
        return false;
    f = fopen("assets/Mono.ttf", "rb");
    if (!f)
        return false;
    n = fread(mono_data, 1, sizeof mono_data, f);
    fclose(f);
    return n && n < sizeof mono_data && stbtt_InitFont(&mono, mono_data, 0);
}
static void rect(int x, int y, int w, int h, int color) {
    if (x < 0) {
        w += x;
        x = 0;
    }
    if (x + w > W)
        w = W - x;
    if (w <= 0)
        return;
    for (int j = y; j < y + h && j < H; j++)
        if (j >= 0)
            memset(canvas + j * W + x, color, w);
}

// All labels are bundled Latin text (ASCII or two-byte UTF-8).
static int label(const char *s, int x, int y, int size, int ink, bool draw) {
    float scale = stbtt_ScaleForPixelHeight(&font, size), pen = x;
    while (*s) {
        int c = (unsigned char)*s++;
        if (c >= 192)
            c = ((c & 31) << 6) | (*s++ & 63);
        int advance;
        stbtt_GetCodepointHMetrics(&font, c, &advance, NULL);
        if (draw) {
            int w, h, dx, dy;
            unsigned char *b = stbtt_GetCodepointBitmap(&font, scale, scale, c, &w, &h, &dx, &dy);
            for (int j = 0; j < h; j++)
                for (int i = 0; i < w; i++) {
                    int px = (int)pen + dx + i, py = y + dy + j;
                    if (px < 0 || px >= W || py < 0 || py >= H)
                        continue;
                    unsigned char *p = canvas + py * W + px;
                    *p += (ink - *p) * b[j * w + i] / 255;
                }
            stbtt_FreeBitmap(b, NULL);
        }
        pen += scale * advance;
    }
    return (int)pen - x;
}
// Drawing and touch dispatch share exactly the same rectangles.
typedef struct {
    int w, h, x, y, key;
    bool draw;
} Layout;
static void cell(Layout *l, int row, int height, int col, int span, int total, const char *text,
                 int key, bool dark) {
    int x = l->w * col / total, y = l->h * row / 100, w = l->w * (col + span) / total - x,
        h = l->h * (row + height) / 100 - y;
    if (!l->draw) {
        if (l->x >= x && l->x < x + w && l->y >= y && l->y < y + h)
            l->key = key;
        return;
    }
    int pad = l->w / 250 + 1;
    rect(x + pad, y + pad, w - 2 * pad, h - 2 * pad, 0);
    if (!dark)
        rect(x + pad + 1, y + pad + 1, w - 2 * pad - 2, h - 2 * pad - 2, 255);
    int size = l->w / (total == 10 ? 17 : 22);
    if (size > h * 2 / 3)
        size = h * 2 / 3;
    int len = label(text, 0, 0, size, 0, false);
    if (len > w - pad * 5) {
        size = size * (w - pad * 5) / len;
        len = label(text, 0, 0, size, 0, false);
    }
    label(text, x + (w - len) / 2, y + h / 2 + size / 4, size, dark ? 255 : 0, true);
}
static int toolbar(const Client *c) { return c->keyboard ? 39 : c->shortcuts ? 74 : 84; }
// Scale the whole grid together so individual cells never drift.
static void draw_logo(int top, int bottom, int max_width) {
    if (bottom <= top)
        return;
    int width = (bottom - top) * 439 / 104;
    if (width > max_width)
        width = max_width;
    int height = width * 104 / 439;
    int left = (W - width) / 2, start = (top + bottom - height) / 2;
    for (int y = 0; y < height; y++) {
        int v = y * 104 / height;
        for (int x = 0; x < width; x++) {
            int u = x * 439 / width;
            if (u >= 76 && u < 140) {
                if ((sword[v] >> (u - 76)) & 1)
                    canvas[(start + y) * W + left + x] = 0;
            } else if (v >= 29 && v < 92 && u >= 4 && u < 436 &&
                       wordmark[(v - 29) / 9][(u - 4) / 8] == '#' &&
                       (hash_cell[(v - 29) % 9] >> ((u - 4) % 8)) & 1) {
                canvas[(start + y) * W + left + x] = 0;
            }
        }
    }
}
static void home(Layout *l, const Client *c) {
    int w = l->w, h = l->h, m = w / 12;
    if (l->draw) {
        label(TEXT_CLIENT, m, h * 8 / 100, w / 28, 0, true);
        rect(m, h / 10, w - 2 * m, 2, 0);
        draw_logo(h * 12 / 100, h * 36 / 100, w - 2 * m);
        label(TEXT_CURRENT, m, h * 42 / 100, w / 28, 0, true);
        char address[144];
        if (c->host[0])
            snprintf(address, sizeof address, "%s:%s", c->host, c->port);
        else
            strcpy(address, TEXT_EMPTY);
        int size = w / 14;
        int len = label(address, 0, 0, size, 0, false);
        if (len > w - 2 * m)
            size = size * (w - 2 * m) / len;
        label(address, m, h * 50 / 100, size, 0, true);
        label(TEXT_WARNING, m, h * 91 / 100, w / 26, 0, true);
    }
    cell(l, 2, 7, 9, 2, 12, TEXT_EXIT, QUIT, false);
    cell(l, 56, 10, 1, 10, 12, c->host[0] ? TEXT_CONNECT : TEXT_NEW, CONNECT, true);
    if (c->host[0])
        cell(l, 68, 10, 1, 10, 12, TEXT_SERVER, EDIT_SERVER, false);
}
static void controls(Layout *l, const Client *c) {
    if (c->home) {
        home(l, c);
        return;
    }
    bool live = c->status == ONLINE || c->status == CONNECTING;
    cell(l, 0, 6, 0, 4, 10, live ? TEXT_CLOSE : TEXT_CONNECT, CONNECT, true);
    cell(l, 0, 6, 4, 2, 10, live ? TEXT_SHORTCUTS : TEXT_HOME, live ? SHORTCUTS : HOME,
         c->shortcuts);
    cell(l, 0, 6, 6, 2, 10, c->wide ? "40 col" : "80 col", WIDTH, false);
    cell(l, 0, 6, 8, 2, 10, TEXT_EXIT, QUIT, false);
    int row = toolbar(c);
    const char *names[] = {TEXT_TOP, TEXT_DOWN, TEXT_END, TEXT_PREV, TEXT_NEXT, TEXT_MASK};
    int keys[] = {PAGE_UP, PAGE_DOWN, END, PREVIOUS, NEXT, MASK};
    if (!c->editing)
        for (int i = 0; i < 6; i++)
            cell(l, row, 7, i, 1, 6, names[i], keys[i],
                 (i == 5 && (c->secret || c->net.echo)) || (i == 2 && c->term.scroll));
    cell(l, row + 7, 9, 8, 2, 10,
         c->keyboard  ? TEXT_RESET
         : c->editing ? TEXT_CONNECT
                      : TEXT_SEND,
         c->keyboard ? CLEAR_INPUT : ENTER, !c->keyboard);
    if (!l->draw && l->y >= l->h * (row + 7) / 100 && l->y < l->h * (row + 16) / 100 &&
        l->x < l->w * 8 / 10)
        l->key = TOGGLE;
    if (!c->keyboard) {
        if (!c->shortcuts)
            return;
        const char *moves[] = {TEXT_NORTH, TEXT_EAST, TEXT_SOUTH, TEXT_WEST, TEXT_LOOK, TEXT_BAG};
        for (int i = 0; i < 6; i++)
            cell(l, 90, 10, i, 1, 6, moves[i], i, false);

        return;
    }
    const char *letters[] = {"qwertyuiop", "asdfghjkl-", "zxcvbnm.,/"};
    const char *symbols[] = {"1234567890", "!@#$%^&*()", "_+=:;?\"'\\|"};
    const char *extra[] = {"1234567890", "<>[]{}~`/-", ".,:;?+@#$!"};
    for (int r = 0; r < 3; r++)
        for (int i = 0; i < 10; i++) {
            int index = r * 10 + i;
            char ch = (c->symbols ? symbols : c->accents ? extra : letters)[r][i];
            if (c->shift && ch >= 'a' && ch <= 'z')
                ch -= 32;
            char text[] = {ch, 0, 0};
            int key = ch;
            if (c->accents && index < 12) {
                memcpy(text, &TEXT_ACCENTS[2 * index], 2);
                key = 512 + index;
            }
            cell(l, 55 + r * 9, 9, i, 1, 10, text, key, false);
        }
    cell(l, 82, 9, 0, 1, 4, "Shift", SHIFT, c->shift);
    cell(l, 82, 9, 1, 1, 4, "123", SYMBOLS, c->symbols);
    cell(l, 82, 9, 2, 1, 4, "ABC+", ACCENTS, c->accents);
    cell(l, 82, 9, 3, 1, 4, TEXT_DELETE, ERASE, false);
    cell(l, 91, 9, 0, 1, 4, TEXT_HIDE, TOGGLE, false);
    cell(l, 91, 9, 1, 2, 4, TEXT_SPACE, ' ', false);
    cell(l, 91, 9, 3, 1, 4, c->editing ? TEXT_CONNECT : TEXT_SEND, ENTER, true);
}
int control(const Client *c, int x, int y, int w, int h) {
    Layout l = {w, h, x, y, -1, false};
    controls(&l, c);
    return l.key;
}

// Fixed advance keeps text maps aligned, including trailing spaces.
static void line(const uint32_t *chars, int count, int x, int baseline, int width) {
    int advance;
    stbtt_GetCodepointHMetrics(&mono, 'M', &advance, NULL);
    float scale = (float)width / advance;
    for (int i = 0; i < count && chars[i]; i++, x += width) {
        int ch = chars[i];
        if (ch == ' ')
            continue;
        if (!stbtt_FindGlyphIndex(&mono, ch))
            ch = '?';
        int w, h, dx, dy;
        unsigned char *b = stbtt_GetCodepointBitmap(&mono, scale, scale, ch, &w, &h, &dx, &dy);
        for (int j = 0; j < h; j++)
            for (int k = 0; k < w; k++) {
                int px = x + dx + k, py = baseline + dy + j;
                if (px >= 0 && px < W && py >= 0 && py < H)
                    canvas[py * W + px] = 255 - b[j * w + k];
            }
        stbtt_FreeBitmap(b, NULL);
    }
}
static void input_line(const Client *c, int row, int cw) {
    if (!c->input[0]) {
        label(c->editing                 ? "HOST PORT"
              : c->secret || c->net.echo ? TEXT_SECRET
                                         : TEXT_TYPE,
              W / 40, H * (row + 13) / 100, W / 22, 80, true);
        return;
    }
    uint32_t chars[INPUT] = {0};
    unsigned n = 0;
    const unsigned char *s = (const unsigned char *)c->input;
    while (*s) {
        unsigned u = *s++;
        if (u >= 192) {
            int more = u >= 240 ? 3 : u >= 224 ? 2 : 1;
            u &= 63 >> more;
            while (more-- && (*s & 192) == 128)
                u = (u << 6) | (*s++ & 63);
        }
        chars[n++] = c->secret || c->net.echo ? '*' : u;
    }
    line(chars + (n > 30 ? n - 30 : 0), 30, W / 40, H * (row + 13) / 100, cw);
}
void draw_client(const Client *c, unsigned char *pixels, int w, int h) {
    W = w;
    H = h;
    canvas = pixels;
    memset(canvas, 255, w * h);
    Layout l = {.w = w, .h = h, .draw = true};
    controls(&l, c);
    if (c->home)
        return;
    const char *states[] = {TEXT_OFFLINE, TEXT_PENDING, TEXT_ONLINE};
    char status[64];
    if (c->editing)
        strcpy(status, TEXT_NEW);
    else
        snprintf(status, sizeof status, "%s   %.22s:%s", states[c->status], c->host, c->port);
    label(status, w / 40, h / 10, w / 29, 0, true);
    int columns = c->wide ? COLS : COLS / 2;
    int row = toolbar(c), cw = w / (columns + 2), dy = cw * 2 + 1;
    int last = h * row / 100 - cw;
    int lines = (last - h * 11 / 100) / dy;
    const Terminal *t = &c->term;
    unsigned end = t->scroll;
    if (end == 0 && t->col == 0 && t->count)
        end++;
    int shown = 0;
    for (unsigned i = end; i <= t->count && shown < lines; i++) {
        const uint32_t *chars = t->rows[(t->head + ROWS - i) % ROWS];
        if (!c->wide && chars[columns]) {
            line(chars + columns, columns, (w - columns * cw) / 2, last - dy * shown++, cw);
            if (shown == lines)
                break;
        }
        line(chars, columns, (w - columns * cw) / 2, last - dy * shown++, cw);
    }
    if (c->editing) {
        int bottom = last - (shown < 2 ? 2 : shown) * dy;
        draw_logo(h * 11 / 100, bottom, w * 2 / 3);
    }
    rect(w / 50, h * (row + 15) / 100, w * 75 / 100, 2, 0);
    input_line(c, row, w / 42);
}
