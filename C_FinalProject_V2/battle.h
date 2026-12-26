#ifndef BATTLE_H
#define BATTLE_H

#include "game_types.h"

// 執行一次刷怪戰鬥，並將戰鬥紀錄寫入 log_buf
void run_battle_session(Player* p, Inventory* inv, char* log_buf, int buf_size);

#endif#pragma once
