#include "achievement.h"
#include <string.h>

void initAchievements(AchievementState *state) {
    if (state == NULL) return;
    memset(state, 0, sizeof(AchievementState));

    state->items[0] = (Achievement){
        ACH_FIRST_STEP, "First Victory", "Reach Stage 2", 100, 1, 0
    };
    state->items[1] = (Achievement){
        ACH_SLAY_MINI_BOSS, "Chief Hunter", "Clear Stage 5 Mini Boss", 300, 2, 0
    };
    state->items[2] = (Achievement){
        ACH_SLAY_DEMON_KING, "Demon Slayer", "Clear Stage 10 Big Boss", 600, 3, 0
    };
    state->items[3] = (Achievement){
        ACH_CONQUER_ALL_STAGES, "Arena Champion", "Reach Stage 20", 1500, 5, 0
    };
    state->items[4] = (Achievement){
        ACH_COLLECTOR_5, "Squad Builder", "Collect 5 characters", 200, 1, 0
    };
    state->items[5] = (Achievement){
        ACH_COLLECTOR_15, "Grand Roster", "Collect 15 characters", 500, 3, 0
    };
    state->items[6] = (Achievement){
        ACH_VETERAN_LEVEL_5, "Rising Commander", "Reach Player Level 5", 250, 2, 0
    };
    state->items[7] = (Achievement){
        ACH_TREASURE_1000_GOLD, "Gold Hoarder", "Hold 1000 Gold at once", 200, 1, 0
    };
}

static int checkCondition(AchievementId id, const Player *player) {
    switch (id) {
        case ACH_FIRST_STEP:         return player->stage >= 2;
        case ACH_SLAY_MINI_BOSS:     return player->stage >= 6;
        case ACH_SLAY_DEMON_KING:    return player->stage >= 11;
        case ACH_CONQUER_ALL_STAGES: return player->stage >= MAX_STAGE;
        case ACH_COLLECTOR_5:        return player->characterCount >= 5;
        case ACH_COLLECTOR_15:       return player->characterCount >= 15;
        case ACH_VETERAN_LEVEL_5:    return player->level >= 5;
        case ACH_TREASURE_1000_GOLD: return player->gold >= 1000;
        default:                     return 0;
    }
}

int updateAchievements(AchievementState *state, Player *player) {
    if (state == NULL || player == NULL) {
        return 0;
    }

    int newlyUnlocked = 0;
    int totalUnlocked = 0;

    for (int i = 0; i < MAX_ACHIEVEMENTS; i++) {
        Achievement *ach = &state->items[i];
        if (!ach->unlocked && checkCondition(ach->id, player)) {
            ach->unlocked = 1;
            player->gold += ach->rewardGold;
            player->tickets += ach->rewardTickets;
            newlyUnlocked++;
        }
        if (ach->unlocked) {
            totalUnlocked++;
        }
    }

    state->unlockedCount = totalUnlocked;
    return newlyUnlocked;
}

int getUnlockedAchievementCount(const AchievementState *state) {
    if (state == NULL) return 0;
    return state->unlockedCount;
}