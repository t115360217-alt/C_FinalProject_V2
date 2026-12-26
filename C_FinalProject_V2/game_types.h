#ifndef GAME_TYPES_H
#define GAME_TYPES_H

#include <stdbool.h>

#define MAX_BAG_SIZE 100
#define EQUIP_SLOTS 5

// 玩家結構體
typedef struct {
    int stats[7];       // A[0..6]: 攻擊, 血量上限, 防禦, 速度, 命中...
    int hp, hp_max;
    int mp, mp_max;
    int xp;
    int level;
    int points;         // 剩餘能力點數
    int money;
    int floor;          // 目前樓層 (1~3)
    int range;          // 刷怪數量
    int heal_bonus;     // 裝備回復加成
    int buff;           // 攻擊力加成 (預設 100)
    int hit;            // 閃避/命中相關 (預設 50)
    bool is_dead;
} Player;

// 怪物結構體
typedef struct {
    const char* name;
    int hp;
    int mp;
    int xp;
    int atk;
    int gold_mult;      // HM (掉錢倍率)
} Monster;

// 裝備/背包結構體
typedef struct {
    const char* name;
    int floor;
    int rarity;         // rr (0 or 1)
    int effect_type;    // 0: 回血加成, 1: 攻擊加成
    bool equipped;      // 是否穿戴中
} Item;

typedef struct {
    Item equips[EQUIP_SLOTS];
    bool equip_used[EQUIP_SLOTS];
    Item bag_items[MAX_BAG_SIZE];
    int bag_count;
} Inventory;

#endif