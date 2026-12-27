#include "client.h"
#include "contact.h"
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <unistd.h>

typedef struct {
    struct input_absinfo x, y;
    int fd;
    Contact contact;
    bool swap, flip_x, flip_y, slots;
} Panel;

// Use slots when available. The Libra H2O has a slotless Cypress panel.
static int acquire(Panel *p) {
    for (int i = 0; i < 32; i++) {
        char path[48];
        snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd < 0)
            continue;
        struct input_absinfo id;
        if (ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &p->x) == 0 &&
            ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &p->y) == 0 &&
            ioctl(fd, EVIOCGABS(ABS_MT_TRACKING_ID), &id) == 0 && p->x.maximum > p->x.minimum &&
            p->y.maximum > p->y.minimum && ioctl(fd, EVIOCGRAB, 1) == 0) {
            fprintf(stderr, "panel=%s ranges=%d,%d\n", path, p->x.maximum, p->y.maximum);
            struct input_absinfo slot = {0};
            p->slots = ioctl(fd, EVIOCGABS(ABS_MT_SLOT), &slot) == 0 && slot.maximum > 0;
            p->fd = fd;
            return 0;
        }
        close(fd);
    }
    return -1;
}

static int pixel(int raw, struct input_absinfo axis, int size) {
    return (int)((long long)(raw - axis.minimum) * (size - 1) / (axis.maximum - axis.minimum));
}

static int next_press(Client *c, Panel *p, int w, int h) {
    struct input_event e;
    Contact *touch = &p->contact;
    while (read(p->fd, &e, sizeof e) == sizeof e) {
        if (e.type == EV_KEY && e.code == BTN_TOUCH && !p->slots) {
            if (!e.value)
                contact_update(touch, false);
            else if (e.value == 1)
                contact_update(touch, true);
        } else if (e.type == EV_ABS) {
            if (e.code == ABS_MT_SLOT)
                touch->slot = e.value;
            if (touch->slot != 0)
                continue;
            if (e.code == ABS_MT_TRACKING_ID)
                contact_update(touch, e.value >= 0);
            else if (e.code == ABS_MT_POSITION_X) {
                touch->raw_x = e.value;
                touch->has_x = true;
            } else if (e.code == ABS_MT_POSITION_Y) {
                touch->raw_y = e.value;
                touch->has_y = true;
            }
        }
        if (e.type != EV_SYN)
            continue;
        if (e.code == SYN_DROPPED)
            return -2;
        if (e.code != SYN_REPORT || !contact_frame(touch))
            continue;
        int x = p->swap ? pixel(touch->raw_y, p->y, w) : pixel(touch->raw_x, p->x, w);
        int y = p->swap ? pixel(touch->raw_x, p->x, h) : pixel(touch->raw_y, p->y, h);
        return control(c, p->flip_x ? w - 1 - x : x, p->flip_y ? h - 1 - y : y, w, h);
    }
    return errno == EAGAIN || errno == EINTR ? -1 : -2;
}

int touch_loop(Client *c, int w, int h, int (*paint)(const Client *, void *), void *context,
               bool swap, bool flip_x, bool flip_y) {
    Panel panel = {.swap = swap, .flip_x = flip_x, .flip_y = flip_y};
    if (acquire(&panel) < 0) {
        fprintf(stderr, "Touch panel unavailable\n");
        return -1;
    }
    int rc = paint(c, context);
    struct pollfd p = {panel.fd, POLLIN, 0};
    while (rc >= 0 && !c->quit) {
        int ready = poll(&p, 1, c->fd >= 0 || c->job ? 100 : -1);
        if (ready < 0 && errno == EINTR)
            continue;
        if (ready < 0 || (p.revents & (POLLERR | POLLHUP | POLLNVAL))) {
            rc = -1;
            break;
        }
        int key = ready ? next_press(c, &panel, w, h) : -1;
        if (key == -2) {
            rc = -1;
            break;
        }
        press(c, key);
        bool dirty = pump(c);
        if (!c->quit && (dirty || key >= 0))
            rc = paint(c, context);
    }
    close(panel.fd);
    return rc;
}
