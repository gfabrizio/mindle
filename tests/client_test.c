#include "client.h"
#include "contact.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Client c;
static void tick(void) {
    pump(&c);
    struct timespec ts = {0, 5000000};
    nanosleep(&ts, NULL);
}
static bool contains(const char *text) {
    for (unsigned i = 0; i < ROWS; i++) {
        char line[COLS + 1] = {0};
        for (unsigned j = 0; j < COLS; j++)
            line[j] = (char)c.term.rows[i][j];
        if (strstr(line, text))
            return true;
    }
    return false;
}
static void expect(const char *text) {
    for (int i = 0; i < 1400 && !contains(text); i++)
        tick();
    if (!contains(text)) {
        fprintf(stderr, "Missing response: %s\n", text);
        exit(1);
    }
}
static void integration(const char *address) {
    init_client(&c);
    press(&c, ENTER);
    edit(&c, address);
    press(&c, ENTER);
    expect("Password:");
    assert(c.status == ONLINE && c.net.echo);
    edit(&c, "test-token");
    press(&c, ENTER);
    expect("Ready.");
    assert(!c.net.echo && !c.saved && !contains("test-token"));
    press(&c, LOOK);
    expect("River bank");
    assert(c.saved == 1);
    edit(&c, "draft");
    press(&c, PREVIOUS);
    assert(!strcmp(c.input, "look"));
    press(&c, NEXT);
    assert(!strcmp(c.input, "draft"));
    for (int i = 0; i < 500 && c.status != OFFLINE; i++)
        tick();
    assert(c.status == OFFLINE);
    press(&c, CONNECT);
    expect("Welcome back");
    disconnect_client(&c);
    puts("TCP negotiation, prompt, hidden input, command and reconnect passed");
}
static void test_protocol(void) {
    init_client(&c);
    memset(&c.term, 0, sizeof c.term);
    unsigned char wire[] = {255,  251,  86,   255, 253, 24,  255,  250,  24,   1,    255,  240,
                            255,  253,  31,   255, 250, 44,  2,    255,  255,  10,   255,  240,
                            27,   '[',  '3',  '1', 'm', 'A', 0xc3, 0xa9, 0xe2, 0x82, 0xac, 0xf0,
                            0x9f, 0x98, 0x80, 27,  ']', 'x', 7,    13,   10,   '>'};
    for (size_t i = 0; i < sizeof wire; i++)
        receive(&c, &wire[i], 1);
    unsigned char replies[] = {255, 254, 86,  255, 251, 24,  255, 250, 24,  0,
                               'M', 'I', 'N', 'D', 'L', 'E', 255, 240, 255, 251,
                               31,  255, 250, 31,  0,   80,  0,   14,  255, 240};
    assert(c.net.used == sizeof replies && !memcmp(c.net.pending, replies, sizeof replies));
    assert(c.term.rows[0][0] == 'A' && c.term.rows[0][1] == 233 && c.term.rows[0][2] == 0x20ac);
    assert(c.term.rows[0][3] == 0x1f600 && c.term.rows[0][4] == 0 && c.term.rows[1][0] == '>');
    for (int i = 0; i < ROWS + 20; i++)
        append(&c.term, "abc\n");
    assert(c.term.count == ROWS - 1);
    press(&c, PAGE_UP);
    unsigned old = c.term.scroll;
    append(&c.term, "def\n");
    assert(c.term.scroll == old + 1);
    press(&c, END);
    assert(!c.term.scroll);
    for (int i = 0; i < 100000; i++) {
        unsigned char b = (unsigned char)rand();
        receive(&c, &b, 1);
        assert(c.term.col <= COLS && c.net.used <= sizeof c.net.pending);
    }
}
static void tap(int x, int y) { press(&c, control(&c, x * 6, y * 8, 600, 800)); }
static void test_ui(void) {
    init_client(&c);
    assert(!endpoint(&c, "host 0") && !endpoint(&c, "host 65536") && !endpoint(&c, "host 44x"));
    assert(c.home && !c.keyboard && !c.shortcuts);
    assert(control(&c, 300, 490, 600, 800) == CONNECT);
    assert(control(&c, 300, 780, 600, 800) == -1);
    assert(!c.host[0] && !c.port[0] && c.fd == -1);
    connect_client(&c);
    assert(!c.job && c.status == OFFLINE);
    tap(50, 61);
    assert(!c.home && c.keyboard && c.editing && !c.input[0]);
    edit(&c, "localhost abc");
    press(&c, ENTER);
    assert(c.status == OFFLINE && !c.job);
    tap(50, 3);
    assert(c.home);
    c.home = false;
    c.status = ONLINE;
    assert(control(&c, 450, 650, 600, 800) == -1);
    tap(50, 3);
    assert(c.shortcuts && !c.keyboard);
    assert(control(&c, 50, 760, 600, 800) == NORTH);
    tap(50, 3);
    assert(!c.shortcuts);
    tap(40, 95);
    assert(c.keyboard && !c.shortcuts);
    tap(85, 68);
    tap(85, 59);
    tap(85, 59);
    tap(75, 68);
    assert(!strcmp(c.input, "look"));
    tap(90, 95);
    assert(c.saved == 1);
    tap(59, 42);
    assert(!strcmp(c.input, "look"));
    tap(87, 86);
    assert(!strcmp(c.input, "loo"));
    tap(63, 86);
    tap(5, 59);
    assert(strlen(c.input) == 5);
    press(&c, ERASE);
    assert(strlen(c.input) == 3);
    tap(92, 42);
    assert(c.secret);
    tap(90, 95);
    assert(c.saved == 1 && !c.secret);
    tap(70, 3);
    assert(!c.wide);
    unsigned char *pixels = malloc(1272 * 1696);
    assert(pixels && load_font("assets/Lora.ttf"));
    const int sizes[][2] = {{600, 800}, {1072, 1448}, {1236, 1648}, {1272, 1696}, {1264, 1680}};
    for (int i = 0; i < 5; i++) {
        for (int k = 0; k < 4; k++) {
            c.keyboard = k & 1;
            c.wide = k & 2;
            draw_client(&c, pixels, sizes[i][0], sizes[i][1]);
        }
    }
    free(pixels);
    puts("Touch, layout, text input, history and decoder tests passed");
}
static void test_contacts(void) {
    init_client(&c);
    c.home = false;
    c.status = ONLINE;
    c.keyboard = true;
    Contact t = {0};
    contact_update(&t, true);
    assert(!contact_frame(&t));
    t.has_x = t.has_y = true;
    // The Libra repeats its tracking ID on every movement frame.
    for (int i = 0; i < 100; i++) {
        contact_update(&t, true);
        if (contact_frame(&t))
            tap(85, 59);
    }
    assert(!strcmp(c.input, "o"));
    contact_update(&t, false);
    assert(!contact_frame(&t));
    contact_update(&t, true);
    if (contact_frame(&t))
        tap(85, 59);
    assert(!strcmp(c.input, "oo"));
    tap(90, 50);
    assert(!*c.input);
}
// Check the M, sword and E independently in the otherwise empty logo area.
static void check_logo(const unsigned char *pixels, int left, int width) {
    const int positions[] = {8, 24, 94};
    for (int i = 0; i < 3; i++) {
        int x = left + width * positions[i] / 100;
        int ink = 0;
        for (int y = 150; y < 210; y++)
            for (int j = x; j < x + 8; j++)
                ink += pixels[y * 600 + j] == 0;
        assert(ink > 10);
    }
}
static void test_session(void) {
    init_client(&c);
    unsigned char pixels[600 * 800];
    draw_client(&c, pixels, 600, 800);
    check_logo(pixels, 50, 500);
    press(&c, ENTER);
    assert(c.editing && !c.host[0] && !c.job);
    draw_client(&c, pixels, 600, 800);
    check_logo(pixels, 100, 400);
    edit(&c, "not a valid address");
    press(&c, CONNECT);
    assert(c.editing && !c.job && contains("Enter a host"));
    press(&c, HOME);
    assert(endpoint(&c, "localhost 12345"));
    draw_client(&c, pixels, 600, 800);
    tap(50, 73);
    assert(c.editing);
    press(&c, HOME);
    c.home = false;
    c.status = ONLINE;
    press(&c, SHORTCUTS);
    draw_client(&c, pixels, 600, 800);
    tap(8, 95);
    assert(c.net.used == 7 && !memcmp(c.net.pending, "north\r\n", 7));
    press(&c, TOGGLE);
    press(&c, SHIFT);
    press(&c, control(&c, 30, 480, 600, 800));
    assert(!strcmp(c.input, "Q") && !c.shift);
    press(&c, SYMBOLS);
    tap(5, 59);
    assert(!strcmp(c.input, "Q1"));
    press(&c, ACCENTS);
    tap(5, 59);
    draw_client(&c, pixels, 600, 800);
    press(&c, ERASE);
    assert(!strcmp(c.input, "Q1"));
    press(&c, CLEAR_INPUT);
    edit(&c, "invalid\nline");
    assert(!*c.input);
    edit(&c, "/clear");
    press(&c, ENTER);
    assert(!c.term.count);
    edit(&c, "/help");
    press(&c, ENTER);
    assert(contains("Mindle commands"));
    edit(&c, "/connect");
    press(&c, ENTER);
    assert(contains("Enter a host") && !c.job);
    press(&c, CLEAR_INPUT);
    edit(&c, "private-test");
    unsigned char echo[] = {255, 251, 1};
    receive(&c, echo, sizeof echo);
    assert(c.secret);
    draw_client(&c, pixels, 600, 800);
    press(&c, ENTER);
    assert(!contains("private-test") && c.saved == 1);
    press(&c, CONNECT);
    assert(c.status == OFFLINE && !c.net.used && !c.saved);
    press(&c, HOME);
    press(&c, QUIT);
    assert(c.quit);
    init_client(&c);
    assert(c.home && !c.host[0] && !c.port[0]);
}
int main(int argc, char **argv) {
    test_contacts();
    test_protocol();
    test_ui();
    test_session();
    if (argc == 2)
        integration(argv[1]);
}
