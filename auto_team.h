#ifndef AUTO_TEAM_H
#define AUTO_TEAM_H

#include "game.h"

typedef enum {
    AUTO_TEAM_MAX_POWER = 0,
    AUTO_TEAM_MAX_SYNERGY,
    AUTO_TEAM_BALANCED
} AutoTeamStrategy;

typedef struct {
    int selectedIndices[TEAM_SIZE];
    int selectedCount;
    int totalPower;
    int synergyCount;
    int compositeScore;
} AutoTeamResult;

// 依據指定策略自動挑選最佳隊伍並直接寫入 player->team
// 回傳實際編入隊伍的人數（0 ~ TEAM_SIZE）
int autoBuildTeam(
    Player *player,
    AutoTeamStrategy strategy,
    AutoTeamResult *outResult
);

// 取得策略名稱（方便 UI 顯示）
const char *getAutoTeamStrategyName(AutoTeamStrategy strategy);

#endif /* AUTO_TEAM_H */