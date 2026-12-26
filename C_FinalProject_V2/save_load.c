#include "save_load.h"
#include <stdio.h>
#include <string.h>

// 與 battle.c 一致的掉落物名稱表，用來在讀檔時還原物品名稱
static const char* DROP_NAMES_SAVE[3][2] = {
    { "聖火符", "魔劍" },
    { "萊姆石", "萊姆石" },
    { "磁石符", "技能書" }
};

static const char* get_item_name(int floor, int rarity) {
    int f = floor - 1;
    if (f < 0) f = 0;
    if (f > 2) f = 2;
    int r = (rarity == 1) ? 1 : 0;
    return DROP_NAMES_SAVE[f][r];
}

bool save_game(const char* filename, const Player* p, const Inventory* inv) {
    FILE* fp = fopen(filename, "w");
    if (!fp) return false;

    // 1. 存玩家數值
    fprintf(fp, "%d %d %d %d %d %d %d %d %d %d %d\n",
        p->hp, p->hp_max, p->xp, p->level, p->points, p->money, p->floor,
        p->range, p->heal_bonus, p->buff, p->hit);
    for (int i = 0; i < 7; i++) fprintf(fp, "%d ", p->stats[i]);
    fprintf(fp, "\n");

    // 2. 存 5 個裝備欄
    for (int i = 0; i < EQUIP_SLOTS; i++) {
        if (inv->equip_used[i]) {
            fprintf(fp, "1 %d %d %d %d\n",
                inv->equips[i].floor, inv->equips[i].rarity,
                inv->equips[i].effect_type, inv->equips[i].equipped ? 1 : 0);
        }
        else {
            fprintf(fp, "0\n");
        }
    }

    // 3. 存背包物品
    fprintf(fp, "%d\n", inv->bag_count);
    for (int i = 0; i < inv->bag_count; i++) {
        fprintf(fp, "%d %d %d\n",
            inv->bag_items[i].floor, inv->bag_items[i].rarity,
            inv->bag_items[i].effect_type);
    }

    fclose(fp);
    return true;
}

bool load_game(const char* filename, Player* p, Inventory* inv) {
    FILE* fp = fopen(filename, "r");
    if (!fp) return false;

    // 1. 讀玩家數值
    if (fscanf(fp, "%d %d %d %d %d %d %d %d %d %d %d",
        &p->hp, &p->hp_max, &p->xp, &p->level, &p->points, &p->money, &p->floor,
        &p->range, &p->heal_bonus, &p->buff, &p->hit) != 11) {
        fclose(fp);
        return false;
    }
    if (p->range < 5 || p->range > 100) p->range = 5;
    for (int i = 0; i < 7; i++) fscanf(fp, "%d", &p->stats[i]);
    p->is_dead = false;

    // 2. 清空並讀回裝備欄
    memset(inv, 0, sizeof(Inventory));
    for (int i = 0; i < EQUIP_SLOTS; i++) {
        int used = 0;
        if (fscanf(fp, "%d", &used) == 1 && used == 1) {
            int eq = 0;
            fscanf(fp, "%d %d %d %d",
                &inv->equips[i].floor, &inv->equips[i].rarity,
                &inv->equips[i].effect_type, &eq);
            inv->equips[i].equipped = (eq == 1);
            inv->equips[i].name = get_item_name(inv->equips[i].floor, inv->equips[i].rarity);
            inv->equip_used[i] = true;
        }
    }

    // 3. 讀回背包物品
    int count = 0;
    if (fscanf(fp, "%d", &count) == 1) {
        if (count > MAX_BAG_SIZE) count = MAX_BAG_SIZE;
        inv->bag_count = count;
        for (int i = 0; i < count; i++) {
            fscanf(fp, "%d %d %d",
                &inv->bag_items[i].floor, &inv->bag_items[i].rarity,
                &inv->bag_items[i].effect_type);
            inv->bag_items[i].equipped = false;
            inv->bag_items[i].name = get_item_name(inv->bag_items[i].floor, inv->bag_items[i].rarity);
        }
    }

    fclose(fp);
    return true;
}
