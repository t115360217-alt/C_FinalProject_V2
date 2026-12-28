#include "player_bag.h"
#include <string.h>

void init_player(Player* p, Inventory* inv) {
    memset(p, 0, sizeof(Player));
    for (int i = 0; i < 7; i++) p->stats[i] = 1;
    p->hp_max = 500 + p->stats[1] * 500;
    p->hp = p->hp_max;
    p->level = 1;
    p->points = 14;
    p->money = 1000;
    p->floor = 1;
    p->range = 5;
    p->buff = 100;
    p->hit = 50;
    p->is_dead = false;

    memset(inv, 0, sizeof(Inventory));
}

bool add_stat_point(Player* p, int stat_index) {
    if (p->points <= 0 || stat_index < 0 || stat_index >= 7) return false;
    p->stats[stat_index]++;
    p->points--;
    if (stat_index == 1) { // 更新血量上限
        p->hp_max = 500 + p->stats[1] * 500;
        p->hp += 500;
    }
    return true;
}

int get_heal_cost(const Player* p, bool full_heal) {
    return full_heal ? (p->level * p->level * 50) : (p->level * 100);
}

bool heal_player(Player* p, bool full_heal) {
    int cost = get_heal_cost(p, full_heal);
    if (p->money < cost || p->hp >= p->hp_max) return false;
    p->money -= cost;
    if (full_heal) p->hp = p->hp_max;
    else {
        p->hp += 100;
        if (p->hp > p->hp_max) p->hp = p->hp_max;
    }
    return true;
}

void add_item_to_inventory(Inventory* inv, const char* name, int floor, int rarity) {
    Item item = { name, floor, rarity, (floor - 1 + rarity) % 2, false };
    for (int i = 0; i < EQUIP_SLOTS; i++) {
        if (!inv->equip_used[i]) {
            inv->equips[i] = item;
            inv->equip_used[i] = true;
            return;
        }
    }
    if (inv->bag_count < MAX_BAG_SIZE) {
        inv->bag_items[inv->bag_count++] = item;
    }
}

void toggle_equip(Player* p, Inventory* inv, int slot_index) {
    if (slot_index < 0 || slot_index >= EQUIP_SLOTS || !inv->equip_used[slot_index]) return;
    Item* it = &inv->equips[slot_index];
    if (!it->equipped) {
        it->equipped = true;
        if (it->effect_type == 0) p->heal_bonus += 1;
        else p->buff += 20;
    }
    else {
        it->equipped = false;
        if (it->effect_type == 0) p->heal_bonus -= 1;
        else p->buff -= 20;
    }
}

// 販賣背包物品
bool sell_bag_item(Player* p, Inventory* inv, int bag_index) {
    if (bag_index < 0 || bag_index >= inv->bag_count) return false;

    // 依樓層與稀有度計算售價
    Item it = inv->bag_items[bag_index];
    int price = it.floor * 150 + it.rarity * 100;
    p->money += price;

    // 將後面的物品往前補位
    for (int i = bag_index; i < inv->bag_count - 1; i++) {
        inv->bag_items[i] = inv->bag_items[i + 1];
    }
    inv->bag_count--;
    return true;
}

// 將背包物品與裝備欄替換
bool swap_equip_with_bag(Player* p, Inventory* inv, int bag_index, int equip_slot) {
    if (bag_index < 0 || bag_index >= inv->bag_count) return false;
    if (equip_slot < 0 || equip_slot >= EQUIP_SLOTS) return false;

    Item new_item = inv->bag_items[bag_index];
    new_item.equipped = false;

    if (inv->equip_used[equip_slot]) {
        // 如果原欄位有裝東西，先卸下它的效果再放回背包
        Item old_item = inv->equips[equip_slot];
        if (old_item.equipped) {
            if (old_item.effect_type == 0) p->heal_bonus -= 1;
            else p->buff -= 20;
            old_item.equipped = false;
        }
        inv->equips[equip_slot] = new_item;
        inv->bag_items[bag_index] = old_item;
    }
    else {
        // 原欄位是空的，直接放上去並移除背包項目
        inv->equips[equip_slot] = new_item;
        inv->equip_used[equip_slot] = true;
        for (int i = bag_index; i < inv->bag_count - 1; i++) {
            inv->bag_items[i] = inv->bag_items[i + 1];
        }
        inv->bag_count--;
    }
    return true;
}

int sell_all_bag_items(Player* p, Inventory* inv) {
    if (inv->bag_count <= 0) return 0;

    int total_price = 0;
    for (int i = 0; i < inv->bag_count; i++) {
        Item it = inv->bag_items[i];
        total_price += it.floor * 150 + it.rarity * 100;
    }

    p->money += total_price;
    inv->bag_count = 0;
    return total_price;
}