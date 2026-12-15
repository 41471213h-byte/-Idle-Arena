#include "auto_team.h"
#include "character.h"
#include <string.h>

static int countSynergiesForSelection(
    const Player *player,
    const int indices[],
    int count
) {
    int classCounts[6] = {0};
    int ssrCount = 0;

    for (int i = 0; i < count; i++) {
        const Character *c = &player->collection[indices[i]];
        int cls = (int)c->classType;
        if (cls >= 0 && cls < 6) {
            classCounts[cls]++;
        }
        if (c->rarity == SSR) {
            ssrCount++;
        }
    }

    int distinctClasses = 0;
    int hasDuplicateClass = 0;
    for (int cls = 0; cls < 6; cls++) {
        if (classCounts[cls] > 0) distinctClasses++;
        if (classCounts[cls] >= 2) hasDuplicateClass = 1;
    }

    int synergies = 0;
    if (distinctClasses >= 3) synergies++;                         // Balanced Trio
    if (classCounts[WARRIOR] > 0 && classCounts[GUARDIAN] > 0) synergies++; // Iron Vanguard
    if (classCounts[MAGE] > 0 && classCounts[PRIEST] > 0) synergies++;      // Arcane Sanctum
    if (classCounts[ASSASSIN] > 0 && classCounts[ARCHER] > 0) synergies++;  // Shadow Volley
    if (hasDuplicateClass) synergies++;                            // Twin Mastery
    if (ssrCount >= 2) synergies++;                                // Legendary Squad

    return synergies;
}

static int calcTotalPower(const int powers[], const int indices[], int count) {
    int total = 0;
    for (int i = 0; i < count; i++) {
        total += powers[indices[i]];
    }
    return total;
}

static int calcCompositeScore(int totalPower, int synergyCount) {
    // 每多一條羈絆視為整體實戰能力提升 12%
    double multiplier = 1.0 + 0.12 * (double)synergyCount;
    return (int)((double)totalPower * multiplier + 0.5);
}

static int isBetterCandidate(
    AutoTeamStrategy strategy,
    int candPower,
    int candSynergy,
    int candScore,
    const AutoTeamResult *best
) {
    if (best->selectedCount == 0) {
        return 1;
    }

    switch (strategy) {
        case AUTO_TEAM_MAX_POWER:
            if (candPower != best->totalPower) return candPower > best->totalPower;
            return candSynergy > best->synergyCount;

        case AUTO_TEAM_MAX_SYNERGY:
            if (candSynergy != best->synergyCount) return candSynergy > best->synergyCount;
            return candPower > best->totalPower;

        case AUTO_TEAM_BALANCED:
        default:
            if (candScore != best->compositeScore) return candScore > best->compositeScore;
            if (candPower != best->totalPower) return candPower > best->totalPower;
            return candSynergy > best->synergyCount;
    }
}

static void evaluateCandidate(
    const Player *player,
    const int powers[],
    const int indices[],
    int count,
    AutoTeamStrategy strategy,
    AutoTeamResult *best
) {
    int power = calcTotalPower(powers, indices, count);
    int synergy = countSynergiesForSelection(player, indices, count);
    int score = calcCompositeScore(power, synergy);

    if (isBetterCandidate(strategy, power, synergy, score, best)) {
        for (int i = 0; i < TEAM_SIZE; i++) {
            best->selectedIndices[i] = (i < count) ? indices[i] : -1;
        }
        best->selectedCount = count;
        best->totalPower = power;
        best->synergyCount = synergy;
        best->compositeScore = score;
    }
}

int autoBuildTeam(
    Player *player,
    AutoTeamStrategy strategy,
    AutoTeamResult *outResult
) {
    AutoTeamResult best;
    memset(&best, 0, sizeof(AutoTeamResult));
    for (int i = 0; i < TEAM_SIZE; i++) {
        best.selectedIndices[i] = -1;
    }

    if (player == NULL || player->characterCount <= 0) {
        if (outResult != NULL) *outResult = best;
        return 0;
    }

    int n = player->characterCount;
    if (n > MAX_CHARACTERS) n = MAX_CHARACTERS;

    // 預先計算每位角色的戰力，避免在組合迴圈內重複計算
    int powers[MAX_CHARACTERS];
    for (int i = 0; i < n; i++) {
        powers[i] = getCombatPower(player->collection[i]);
    }

    if (n <= TEAM_SIZE) {
        // 角色數不足或剛好等於隊伍上限，直接全員上場
        int indices[TEAM_SIZE];
        for (int i = 0; i < n; i++) {
            indices[i] = i;
        }
        evaluateCandidate(player, powers, indices, n, strategy, &best);
    } else {
        // 枚舉所有 3 人組合 C(n, 3) 找出全域最佳解
        for (int i = 0; i < n - 2; i++) {
            for (int j = i + 1; j < n - 1; j++) {
                for (int k = j + 1; k < n; k++) {
                    int indices[TEAM_SIZE] = { i, j, k };
                    evaluateCandidate(player, powers, indices, TEAM_SIZE, strategy, &best);
                }
            }
        }
    }

    // 寫入 player->team
    for (int i = 0; i < TEAM_SIZE; i++) {
        player->team[i] = best.selectedIndices[i];
    }

    if (outResult != NULL) {
        *outResult = best;
    }

    return best.selectedCount;
}

const char *getAutoTeamStrategyName(AutoTeamStrategy strategy) {
    switch (strategy) {
        case AUTO_TEAM_MAX_POWER:   return "Max Power";
        case AUTO_TEAM_MAX_SYNERGY: return "Max Synergy";
        case AUTO_TEAM_BALANCED:    return "Balanced";
        default:                    return "Unknown";
    }
}