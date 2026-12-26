#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game_types.h"
#include "battle.h"
#include "player_bag.h"
#include "save_load.h"

// 元件 ID
#define ID_BTN_START     101
#define ID_BTN_HEAL      102
#define ID_BTN_FLOOR_UP  103
#define ID_BTN_FLOOR_DN  104
#define ID_BTN_SAVE      105
#define ID_BTN_LOAD      106
#define ID_BTN_STAT_BASE 200 // 200~204 對應 5 項能力加點
#define ID_BTN_EQUIP_BASE 300 // 300~304 對應 5 個裝備欄
#define ID_COMBO_RANGE   107   // 刷怪數量下拉選單 ID
#define ID_BTN_SELL      108
#define ID_BTN_SWAP      109
#define ID_COMBO_BAG     110
#define ID_COMBO_SLOT    111

static Player g_player;
static Inventory g_inv;

static HWND hLblHP, hLblPts, hLblLvl, hLblFloor, hLblMoney;
static HWND hLblStats[5], hBtnEquips[5];
static HWND hEditLog;
static HWND hComboRange;       // 下拉選單控制代碼
static HWND hComboBag, hComboSlot;

// 更新畫面所有文字
static void UpdateUI(void) {
    char buf[256];
    sprintf(buf, "目前血量：%d/%d", g_player.hp, g_player.hp_max);
    SetWindowTextA(hLblHP, buf);

    sprintf(buf, "目前點數：%d", g_player.points);
    SetWindowTextA(hLblPts, buf);

    sprintf(buf, "等級：%d --- 距離 %d 點升級", g_player.level, g_player.level * g_player.level * 1000 - g_player.xp);
    SetWindowTextA(hLblLvl, buf);

    sprintf(buf, "現在位置：第 %d 階", g_player.floor);
    SetWindowTextA(hLblFloor, buf);

    sprintf(buf, "目前財產：%d", g_player.money);
    SetWindowTextA(hLblMoney, buf);

    for (int i = 0; i < 5; i++) {
        sprintf(buf, "%d", g_player.stats[i]);
        SetWindowTextA(hLblStats[i], buf);
    }

    for (int i = 0; i < EQUIP_SLOTS; i++) {
        if (g_inv.equip_used[i]) {
            sprintf(buf, "%s\n(%s)", g_inv.equips[i].name, g_inv.equips[i].equipped ? "使用中" : "點擊使用");
            SetWindowTextA(hBtnEquips[i], buf);
        }
        else {
            SetWindowTextA(hBtnEquips[i], "空");
        }
    }

    // 同步刷怪數量下拉選單
    int range_idx = (g_player.range / 5) - 1;
    if (range_idx < 0) range_idx = 0;
    if (range_idx > 19) range_idx = 19;
    SendMessageA(hComboRange, CB_SETCURSEL, range_idx, 0);

    // 更新背包下拉選單
    int prev_sel = (int)SendMessageA(hComboBag, CB_GETCURSEL, 0, 0);
    SendMessageA(hComboBag, CB_RESETCONTENT, 0, 0);
    if (g_inv.bag_count == 0) {
        SendMessageA(hComboBag, CB_ADDSTRING, 0, (LPARAM)"無");
        SendMessageA(hComboBag, CB_SETCURSEL, 0, 0);
    }
    else {
        for (int i = 0; i < g_inv.bag_count; i++) {
            char item_str[64];
            sprintf(item_str, "%s (Lv.%d)", g_inv.bag_items[i].name, g_inv.bag_items[i].floor);
            SendMessageA(hComboBag, CB_ADDSTRING, 0, (LPARAM)item_str);
        }
        if (prev_sel >= 0 && prev_sel < g_inv.bag_count) {
            SendMessageA(hComboBag, CB_SETCURSEL, prev_sel, 0);
        }
        else {
            SendMessageA(hComboBag, CB_SETCURSEL, 0, 0);
        }
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        const char* statNames[5] = { "攻擊力", "血量上限", "防禦力", "速度", "命中率" };
        for (int i = 0; i < 5; i++) {
            CreateWindowA("STATIC", statNames[i], WS_VISIBLE | WS_CHILD | SS_CENTER, 20, 20 + i * 50, 90, 28, hwnd, NULL, NULL, NULL);
            hLblStats[i] = CreateWindowA("STATIC", "1", WS_VISIBLE | WS_CHILD | SS_CENTER, 120, 20 + i * 50, 40, 28, hwnd, NULL, NULL, NULL);
            CreateWindowA("BUTTON", "+", WS_VISIBLE | WS_CHILD, 170, 18 + i * 50, 35, 30, hwnd, (HMENU)(INT_PTR)(ID_BTN_STAT_BASE + i), NULL, NULL);
        }

        hLblHP = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD, 240, 20, 220, 25, hwnd, NULL, NULL, NULL);
        hLblPts = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD, 240, 60, 220, 25, hwnd, NULL, NULL, NULL);
        hLblLvl = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD, 240, 100, 250, 25, hwnd, NULL, NULL, NULL);
        hLblFloor = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD, 240, 140, 220, 25, hwnd, NULL, NULL, NULL);

        CreateWindowA("BUTTON", "前往上一階", WS_VISIBLE | WS_CHILD, 240, 180, 100, 40, hwnd, (HMENU)ID_BTN_FLOOR_UP, NULL, NULL);
        CreateWindowA("BUTTON", "前往下一階", WS_VISIBLE | WS_CHILD, 350, 180, 100, 40, hwnd, (HMENU)ID_BTN_FLOOR_DN, NULL, NULL);

        hLblMoney = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD, 240, 245, 200, 25, hwnd, NULL, NULL, NULL);
        CreateWindowA("BUTTON", "全狀態恢復", WS_VISIBLE | WS_CHILD, 240, 280, 140, 45, hwnd, (HMENU)ID_BTN_HEAL, NULL, NULL);
        CreateWindowA("BUTTON", "START (刷怪)", WS_VISIBLE | WS_CHILD, 390, 280, 120, 45, hwnd, (HMENU)ID_BTN_START, NULL, NULL);

        // 刷怪數量下拉選單 (5 ~ 100)
        CreateWindowA("STATIC", "刷怪數量：", WS_VISIBLE | WS_CHILD, 520, 335, 80, 22, hwnd, NULL, NULL, NULL);
        hComboRange = CreateWindowA("COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
            600, 332, 90, 200,
            hwnd, (HMENU)ID_COMBO_RANGE, NULL, NULL);

        for (int i = 5; i <= 100; i += 5) {
            char num_str[16];
            sprintf(num_str, "%d", i);
            SendMessageA(hComboRange, CB_ADDSTRING, 0, (LPARAM)num_str);
        }
        SendMessageA(hComboRange, CB_SETCURSEL, 0, 0);

        // 背包下拉選單 + 販賣按鈕
        CreateWindowA("STATIC", "背包：", WS_VISIBLE | WS_CHILD, 20, 340, 50, 22, hwnd, NULL, NULL, NULL);
        hComboBag = CreateWindowA("COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST | WS_VSCROLL,
            70, 336, 130, 200,
            hwnd, (HMENU)ID_COMBO_BAG, NULL, NULL);
        CreateWindowA("BUTTON", "販賣", WS_VISIBLE | WS_CHILD, 205, 335, 65, 28, hwnd, (HMENU)ID_BTN_SELL, NULL, NULL);

        // 要換下的裝備位子 + 替換裝備按鈕
        CreateWindowA("STATIC", "替換欄位：", WS_VISIBLE | WS_CHILD, 280, 340, 75, 22, hwnd, NULL, NULL, NULL);
        hComboSlot = CreateWindowA("COMBOBOX", "",
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            355, 336, 55, 160,
            hwnd, (HMENU)ID_COMBO_SLOT, NULL, NULL);
        for (int i = 1; i <= EQUIP_SLOTS; i++) {
            char s[8];
            sprintf(s, "%d", i);
            SendMessageA(hComboSlot, CB_ADDSTRING, 0, (LPARAM)s);
        }
        SendMessageA(hComboSlot, CB_SETCURSEL, 0, 0);
        CreateWindowA("BUTTON", "替換裝備", WS_VISIBLE | WS_CHILD, 415, 335, 90, 28, hwnd, (HMENU)ID_BTN_SWAP, NULL, NULL);

        // 存檔 / 讀檔按鈕
        CreateWindowA("BUTTON", "存檔", WS_VISIBLE | WS_CHILD, 20, 260, 85, 35, hwnd, (HMENU)ID_BTN_SAVE, NULL, NULL);
        CreateWindowA("BUTTON", "讀檔", WS_VISIBLE | WS_CHILD, 120, 260, 85, 35, hwnd, (HMENU)ID_BTN_LOAD, NULL, NULL);

        // 裝備欄
        CreateWindowA("STATIC", "裝備欄：", WS_VISIBLE | WS_CHILD, 20, 370, 80, 22, hwnd, NULL, NULL, NULL);
        for (int i = 0; i < EQUIP_SLOTS; i++) {
            hBtnEquips[i] = CreateWindowA("BUTTON", "空", WS_VISIBLE | WS_CHILD | BS_MULTILINE, 20 + i * 150, 400, 135, 65, hwnd, (HMENU)(INT_PTR)(ID_BTN_EQUIP_BASE + i), NULL, NULL);
        }

        // 右側刷怪顯示區
        hEditLog = CreateWindowA("EDIT", "刷怪顯示區\r\n", WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
            520, 20, 250, 305, hwnd, NULL, NULL, NULL);

        UpdateUI();
        break;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id >= ID_BTN_STAT_BASE && id < ID_BTN_STAT_BASE + 5) {
            if (!add_stat_point(&g_player, id - ID_BTN_STAT_BASE)) {
                MessageBoxA(hwnd, "點數已用盡，請升級以獲取更多！", "提示", MB_OK);
            }
            UpdateUI();
        }
        else if (id >= ID_BTN_EQUIP_BASE && id < ID_BTN_EQUIP_BASE + EQUIP_SLOTS) {
            toggle_equip(&g_player, &g_inv, id - ID_BTN_EQUIP_BASE);
            UpdateUI();
        }
        else if (id == ID_BTN_FLOOR_UP && g_player.floor > 1) {
            g_player.floor--;
            UpdateUI();
        }
        else if (id == ID_BTN_FLOOR_DN && g_player.floor < 3) {
            int next_floor = g_player.floor + 1;
            int req_level = (next_floor == 2) ? 3 : 5;

            if (g_player.level >= req_level) {
                g_player.floor = next_floor;
                UpdateUI();
            }
            else {
                char msg[128];
                sprintf(msg, "等級不足！\n前往第 %d 階需要達到 Lv.%d（目前 Lv.%d）。",
                    next_floor, req_level, g_player.level);
                MessageBoxA(hwnd, msg, "無法前往", MB_OK | MB_ICONWARNING);
            }
        }
        else if (id == ID_BTN_HEAL) {
            if (g_player.hp >= g_player.hp_max) {
                MessageBoxA(hwnd, "當前血量已全滿，不需要恢復！", "提示", MB_OK);
            }
            else {
                int cost = get_heal_cost(&g_player, true);
                if (g_player.money < cost) {
                    char msg[128];
                    sprintf(msg, "金錢不足！\n本次全狀態恢復需要 %d 元（目前只有 %d 元）。",
                        cost, g_player.money);
                    MessageBoxA(hwnd, msg, "無法恢復", MB_OK | MB_ICONWARNING);
                }
                else {
                    char msg[128];
                    sprintf(msg, "是否確定花費 %d 元恢復全部血量？\n（恢復後剩餘財產：%d 元）",
                        cost, g_player.money - cost);
                    int choice = MessageBoxA(hwnd, msg, "確認恢復", MB_YESNO | MB_ICONQUESTION);
                    if (choice == IDYES) {
                        heal_player(&g_player, true);
                        UpdateUI();
                    }
                }
            }
        }
        else if (id == ID_BTN_START) {
            int range = g_player.range > 0 ? g_player.range : 5;
            int buf_size = range * 512 + 1024;
            if (buf_size < 16384) buf_size = 16384;

            char* log_buf = (char*)calloc((size_t)buf_size, 1);
            if (!log_buf) {
                MessageBoxA(hwnd, "記憶體不足，無法產生戰鬥紀錄！", "錯誤", MB_OK | MB_ICONERROR);
                break;
            }

            run_battle_session(&g_player, &g_inv, log_buf, buf_size);
            SetWindowTextA(hEditLog, log_buf);
            free(log_buf);

            UpdateUI();
            if (g_player.is_dead) {
                MessageBoxA(hwnd, "沒有轉生這東西，請珍惜生命！", "Game Over", MB_OK | MB_ICONWARNING);
                init_player(&g_player, &g_inv);
                UpdateUI();
            }
        }
        else if (id == ID_BTN_SAVE) {
            if (save_game("save.txt", &g_player, &g_inv)) {
                MessageBoxA(hwnd, "存檔成功！", "提示", MB_OK);
            }
        }
        else if (id == ID_BTN_LOAD) {
            if (load_game("save.txt", &g_player, &g_inv)) {
                MessageBoxA(hwnd, "讀檔成功！", "提示", MB_OK);
                UpdateUI();
            }
            else {
                MessageBoxA(hwnd, "找不到存檔檔案！", "錯誤", MB_OK);
            }
        }
        else if (id == ID_COMBO_RANGE && HIWORD(wParam) == CBN_SELCHANGE) {
            int idx = (int)SendMessageA(hComboRange, CB_GETCURSEL, 0, 0);
            if (idx >= 0) {
                g_player.range = (idx + 1) * 5;
            }
        }
        else if (id == ID_BTN_SELL) {
            if (g_inv.bag_count == 0) {
                MessageBoxA(hwnd, "背包裡沒有東西可以販賣！", "提示", MB_OK);
            }
            else {
                int bag_idx = (int)SendMessageA(hComboBag, CB_GETCURSEL, 0, 0);
                if (sell_bag_item(&g_player, &g_inv, bag_idx)) {
                    UpdateUI();
                    MessageBoxA(hwnd, "販賣成功，已獲得金錢！", "提示", MB_OK);
                }
            }
        }
        else if (id == ID_BTN_SWAP) {
            if (g_inv.bag_count == 0) {
                MessageBoxA(hwnd, "背包裡沒有裝備可以替換！", "提示", MB_OK);
            }
            else {
                int bag_idx = (int)SendMessageA(hComboBag, CB_GETCURSEL, 0, 0);
                int slot_idx = (int)SendMessageA(hComboSlot, CB_GETCURSEL, 0, 0);
                if (swap_equip_with_bag(&g_player, &g_inv, bag_idx, slot_idx)) {
                    UpdateUI();
                }
            }
        }
        break;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    srand((unsigned int)time(NULL));
    init_player(&g_player, &g_inv);

    WNDCLASSA wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "TextRPGClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("TextRPGClass", "文字爬塔 RPG (C 語言版)", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        100, 100, 810, 520, NULL, NULL, hInstance, NULL);

    MSG msg = { 0 };
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
