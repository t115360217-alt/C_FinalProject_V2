#include "battle.h"
#include "player_bag.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 怪物資料表 [floor-1][rarity]
static const char* MOS_NAMES[3][2] = {
    { "鬼火", "魔石獸" },
    { "史萊姆", "再生史萊姆" },
    { "磁石魁儡", "魔導魁儡" }
};

// {HP, MP, XP, ATK, HM}
static const int MOS_STATS[3][2][5] = {
    { {1000, 1000, 400, 50, 10}, {1500, 1000, 600, 75, 15} },
    { {1500, 1000, 700, 100, 50}, {3000, 1000, 1000, 100, 50} },
    { {2000, 1000, 1500, 125, 30}, {3500, 1000, 2000, 150, 40} }
};

static const char* DROP_NAMES[3][2] = {
    { "聖火符", "魔劍" },
    { "萊姆石", "萊姆石" },
    { "磁石符", "技能書" }
};

// 輔助函式：安全附加文字到緩衝區
static void append_log(char* buf, int buf_size, const char* text) {
    int cur_len = (int)strlen(buf);
    if (cur_len < buf_size - 1) {
        snprintf(buf + cur_len, buf_size - cur_len, "%s", text);
    }
}

void run_battle_session(Player* p, Inventory* inv, char* log_buf, int buf_size) {
    char line[256];
    snprintf(line, sizeof(line), "正在前往第 %d 樓 (預計刷 %d 隻)\r\n", p->floor, p->range);
    append_log(log_buf, buf_size, line);

    int f_idx = p->floor - 1;
    if (f_idx < 0) f_idx = 0;
    if (f_idx > 2) f_idx = 2;

    for (int i = 0; i < p->range; i++) {
        if (p->is_dead) break;

        int rr = rand() % 2;
        Monster m = {
            MOS_NAMES[f_idx][rr],
            MOS_STATS[f_idx][rr][0],
            MOS_STATS[f_idx][rr][1],
            MOS_STATS[f_idx][rr][2],
            MOS_STATS[f_idx][rr][3],
            MOS_STATS[f_idx][rr][4]
        };

        snprintf(line, sizeof(line), "--- 遭遇 %s (HP: %d) ---\r\n", m.name, m.hp);
        append_log(log_buf, buf_size, line);

        int player_hit_rate = 75 + p->stats[4] * 2;
        if (player_hit_rate > 98) player_hit_rate = 98;

        int monster_hit_rate = p->hit;
        if (monster_hit_rate < 5) monster_hit_rate = 5;
        if (monster_hit_rate > 95) monster_hit_rate = 95;

        int monster_spd = f_idx * 3 + rr * 2 + 2;
        bool player_first = (p->stats[3] >= monster_spd);

        // 戰鬥迴圈
        while (m.hp > 0 && p->hp > 0) {
            if (player_first) {
                // 玩家先攻
                if ((rand() % 100) + 1 <= player_hit_rate) {
                    int dmg = p->buff + (p->stats[0] * 10);
                    m.hp -= dmg;
                    if (m.hp < 0) m.hp = 0;
                    snprintf(line, sizeof(line), "攻擊敵方，造成 %d 傷害！敵方剩餘 %d\r\n", dmg, m.hp);
                }
                else {
                    snprintf(line, sizeof(line), "玩家攻擊 MISS!\r\n");
                }
                append_log(log_buf, buf_size, line);

                if (m.hp <= 0) break;

                // 怪物反擊
                if ((rand() % 100) + 1 <= monster_hit_rate) {
                    int dmg = m.atk - (p->stats[2] * 5);
                    if (dmg < 1) dmg = 1;
                    p->hp -= dmg;
                    if (p->hp < 0) p->hp = 0;
                    snprintf(line, sizeof(line), "敵人攻擊造成 %d 傷害，玩家剩餘 %d\r\n", dmg, p->hp);
                }
                else {
                    snprintf(line, sizeof(line), "敵人攻擊 MISS!\r\n");
                }
                append_log(log_buf, buf_size, line);
            }
            else {
                // 怪物先攻
                if ((rand() % 100) + 1 <= monster_hit_rate) {
                    int dmg = m.atk - (p->stats[2] * 5);
                    if (dmg < 1) dmg = 1;
                    p->hp -= dmg;
                    if (p->hp < 0) p->hp = 0;
                    snprintf(line, sizeof(line), "敵人先攻造成 %d 傷害，玩家剩餘 %d\r\n", dmg, p->hp);
                }
                else {
                    snprintf(line, sizeof(line), "敵人攻擊 MISS!\r\n");
                }
                append_log(log_buf, buf_size, line);

                if (p->hp <= 0) break;

                // 玩家後手
                if ((rand() % 100) + 1 <= player_hit_rate) {
                    int dmg = p->buff + (p->stats[0] * 10);
                    m.hp -= dmg;
                    if (m.hp < 0) m.hp = 0;
                    snprintf(line, sizeof(line), "攻擊敵方，造成 %d 傷害！敵方剩餘 %d\r\n", dmg, m.hp);
                }
                else {
                    snprintf(line, sizeof(line), "玩家攻擊 MISS!\r\n");
                }
                append_log(log_buf, buf_size, line);
            }
        }

        if (p->hp <= 0) {
            p->is_dead = true;
            append_log(log_buf, buf_size, "沒有轉生這東西，請珍惜生命！\r\n");
            break;
        }

        // 戰勝獎勵
        p->money += m.gold_mult * 10;
        p->xp += m.xp;
        append_log(log_buf, buf_size, "成功擊敗！\r\n");

        // 機率掉落裝備 (50%)
        if (rand() % 2 == 0) {
            add_item_to_inventory(inv, DROP_NAMES[f_idx][rr], p->floor, rr);
            snprintf(line, sizeof(line), "獲得掉落物：%s\r\n", DROP_NAMES[f_idx][rr]);
            append_log(log_buf, buf_size, line);
        }

        // 升級判定
        while (p->xp >= p->level * p->level * 1000) {
            p->level++;
            p->points += 3;
            snprintf(line, sizeof(line), "★ 升級了！目前等級 %d，獲得 3 點能力點！\r\n", p->level);
            append_log(log_buf, buf_size, line);
        }
    }
}
