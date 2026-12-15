#ifndef SYNERGY_H
#define SYNERGY_H

#include "game.h"

#define MAX_SYNERGIES 6

typedef enum {
    SYN_BALANCED_TRIO = 0,
    SYN_IRON_VANGUARD,
    SYN_ARCANE_SANCTUM,
    SYN_SHADOW_VOLLEY,
    SYN_TWIN_MASTERY,
    SYN_LEGENDARY_SQUAD
} SynergyId;

typedef struct {
    SynergyId id;
    const char *name;
    const char *description;
    int attackPct;
    int defensePct;
    int hpPct;
    int speedFlat;
    int critFlat;
    int dodgeFlat;
    int active;
} SynergyBonus;

typedef struct {
    SynergyBonus list[MAX_SYNERGIES];
    int activeCount;

    // 彙總後的全隊總加成，方便 UI 顯示與套用
    int totalAttackPct;
    int totalDefensePct;
    int totalHpPct;
    int totalSpeedFlat;
    int totalCritFlat;
    int totalDodgeFlat;
} SynergyState;

// 根據陣列中的出戰角色計算羈絆
void evaluateHeroesSynergies(
    const Character heroes[],
    int heroCount,
    SynergyState *outState
);

// 直接根據 player->team 計算羈絆
void evaluateTeamSynergies(
    const Player *player,
    SynergyState *outState
);

// 將已計算的羈絆加成套用到戰鬥副本英雄上（不影響玩家原始收藏）
void applySynergiesToHeroes(
    Character heroes[],
    int heroCount,
    const SynergyState *state
);

// 產生一行已啟用羈絆的文字摘要，回傳寫入字元數
int formatSynergySummary(
    const SynergyState *state,
    char *buffer,
    int bufferSize
);

#endif /* SYNERGY_H */