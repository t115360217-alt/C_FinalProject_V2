#ifndef SAVE_LOAD_H
#define SAVE_LOAD_H

#include "game_types.h"

bool save_game(const char* filename, const Player* p, const Inventory* inv);
bool load_game(const char* filename, Player* p, Inventory* inv);

#endif