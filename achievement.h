#ifndef ACHIEVEMENT_H
#define ACHIEVEMENT_H

#include "game.h"

#define MAX_ACHIEVEMENTS 8

typedef enum {
    ACH_FIRST_STEP = 0,
    ACH_SLAY_MINI_BOSS,
    ACH_SLAY_DEMON_KING,
    ACH_CONQUER_ALL_STAGES,
    ACH_COLLECTOR_5,
    ACH_COLLECTOR_15,
    ACH_VETERAN_LEVEL_5,
    ACH_TREASURE_1000_GOLD
} AchievementId;

typedef struct {
    AchievementId id;
    const char *title;
    const char *description;
    int rewardGold;
    int rewardTickets;
    int unlocked;
} Achievement;

typedef struct {
    Achievement items[MAX_ACHIEVEMENTS];
    int unlockedCount;
} AchievementState;

void initAchievements(AchievementState *state);
int updateAchievements(AchievementState *state, Player *player);
int getUnlockedAchievementCount(const AchievementState *state);

#endif /* ACHIEVEMENT_H */