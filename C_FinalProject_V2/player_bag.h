#ifndef PLAYER_BAG_H
#define PLAYER_BAG_H

#include "game_types.h"

void init_player(Player* p, Inventory* inv);
bool add_stat_point(Player* p, int stat_index);
bool heal_player(Player* p, bool full_heal);
void add_item_to_inventory(Inventory* inv, const char* name, int floor, int rarity);
void toggle_equip(Player* p, Inventory* inv, int slot_index);
bool sell_bag_item(Player* p, Inventory* inv, int bag_index);
bool swap_equip_with_bag(Player* p, Inventory* inv, int bag_index, int equip_slot);
int get_heal_cost(const Player* p, bool full_heal);
int sell_all_bag_items(Player* p, Inventory* inv);

#endif
