#pragma once
#include <stdbool.h>

// Snow panels repeat the tracking ID on motion and only send BTN_TOUCH=0
// on lift. Slot-based panels signal lift with a negative tracking ID.
typedef struct {
    bool down, reported, has_x, has_y;
    int slot, raw_x, raw_y;
} Contact;

static inline void contact_update(Contact *c, bool down) {
    if (!down)
        c->reported = false;
    c->down = down;
}

static inline bool contact_frame(Contact *c) {
    if (!c->down || c->reported || !c->has_x || !c->has_y)
        return false;
    c->reported = true;
    return true;
}
