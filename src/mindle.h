#pragma once
#include <stdbool.h>

enum Action { NORTH, EAST, SOUTH, WEST, LOOK, BAG, ACTIONS };
bool load_font(const char *path);
