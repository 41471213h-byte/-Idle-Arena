#include "synergy.h"
#include <stdio.h>
#include <string.h>

static void initSynergyDefinitions(SynergyState *state) {
    memset(state, 0, sizeof(SynergyState));

    state->list[SYN_BALANCED_TRIO] = (SynergyBonus){
        SYN_BALANCED_TRIO,
        "Balanced Trio",
        "3 distinct classes: ATK +10%, HP +10%",
        10, 0, 10, 0, 0, 0, 0
    };
    state->list[SYN_IRON_VANGUARD] = (SynergyBonus){
        SYN_IRON_VANGUARD,
        "Iron Vanguard",
        "Warrior + Guardian: DEF +20%, HP +10%",
        0, 20, 10, 0, 0, 0, 0
    };
    state->list[SYN_ARCANE_SANCTUM] = (SynergyBonus){
        SYN_ARCANE_SANCTUM,
        "Arcane Sanctum",
        "Mage + Priest: ATK +15%, SPD +2",
        15, 0, 0, 2, 0, 0, 0
    };
    state->list[SYN_SHADOW_VOLLEY] = (SynergyBonus){
        SYN_SHADOW_VOLLEY,
        "Shadow Volley",
        "Assassin + Archer: CRIT +10%, DODGE +5%",
        0, 0, 0, 0, 10, 5, 0
    };
    state->list[SYN_TWIN_MASTERY] = (SynergyBonus){
        SYN_TWIN_MASTERY,
        "Twin Mastery",
        "2+ same class: ATK +12%",
        12, 0, 0, 0, 0, 0, 0
    };
    state->list[SYN_LEGENDARY_SQUAD] = (SynergyBonus){
        SYN_LEGENDARY_SQUAD,
        "Legendary Squad",
        "2+ SSR heroes: ATK +10%, DEF +10%, SPD +3",
        10, 10, 0, 3, 0, 0, 0
    };
}

static int applyPercentBonus(int baseValue, int pct) {
    if (pct <= 0) return baseValue;
    double scaled = (double)baseValue * (1.0 + (double)pct / 100.0);
    int result = (int)(scaled + 0.5);
    return (result < 1) ? 1 : result;
}

static int clampRate(int value) {
    if (value < 0) return 0;
    if (value > 100) return 100;
    return value;
}

void evaluateHeroesSynergies(
    const Character heroes[],
    int heroCount,
    SynergyState *outState
) {
    if (outState == NULL) return;
    initSynergyDefinitions(outState);

    if (heroes == NULL || heroCount <= 0) {
        return;
    }

    int count = (heroCount > TEAM_SIZE) ? TEAM_SIZE : heroCount;
    int classCounts[6] = {0};
    int ssrCount = 0;

    for (int i = 0; i < count; i++) {
        int cls = (int)heroes[i].classType;
        if (cls >= 0 && cls < 6) {
            classCounts[cls]++;
        }
        if (heroes[i].rarity == SSR) {
            ssrCount++;
        }
    }

    int distinctClasses = 0;
    int hasDuplicateClass = 0;
    for (int c = 0; c < 6; c++) {
        if (classCounts[c] > 0) distinctClasses++;
        if (classCounts[c] >= 2) hasDuplicateClass = 1;
    }

    if (distinctClasses >= 3) {
        outState->list[SYN_BALANCED_TRIO].active = 1;
    }
    if (classCounts[WARRIOR] > 0 && classCounts[GUARDIAN] > 0) {
        outState->list[SYN_IRON_VANGUARD].active = 1;
    }
    if (classCounts[MAGE] > 0 && classCounts[PRIEST] > 0) {
        outState->list[SYN_ARCANE_SANCTUM].active = 1;
    }
    if (classCounts[ASSASSIN] > 0 && classCounts[ARCHER] > 0) {
        outState->list[SYN_SHADOW_VOLLEY].active = 1;
    }
    if (hasDuplicateClass) {
        outState->list[SYN_TWIN_MASTERY].active = 1;
    }
    if (ssrCount >= 2) {
        outState->list[SYN_LEGENDARY_SQUAD].active = 1;
    }

    for (int i = 0; i < MAX_SYNERGIES; i++) {
        const SynergyBonus *b = &outState->list[i];
        if (!b->active) continue;

        outState->activeCount++;
        outState->totalAttackPct += b->attackPct;
        outState->totalDefensePct += b->defensePct;
        outState->totalHpPct += b->hpPct;
        outState->totalSpeedFlat += b->speedFlat;
        outState->totalCritFlat += b->critFlat;
        outState->totalDodgeFlat += b->dodgeFlat;
    }
}

void evaluateTeamSynergies(
    const Player *player,
    SynergyState *outState
) {
    if (outState == NULL) return;
    initSynergyDefinitions(outState);

    if (player == NULL) return;

    Character teamHeroes[TEAM_SIZE];
    int count = 0;

    for (int i = 0; i < TEAM_SIZE; i++) {
        int idx = player->team[i];
        if (idx >= 0 && idx < player->characterCount && idx < MAX_CHARACTERS) {
            teamHeroes[count++] = player->collection[idx];
        }
    }

    evaluateHeroesSynergies(teamHeroes, count, outState);
}

void applySynergiesToHeroes(
    Character heroes[],
    int heroCount,
    const SynergyState *state
) {
    if (heroes == NULL || heroCount <= 0 || state == NULL || state->activeCount == 0) {
        return;
    }

    int count = (heroCount > TEAM_SIZE) ? TEAM_SIZE : heroCount;
    for (int i = 0; i < count; i++) {
        heroes[i].attack = applyPercentBonus(heroes[i].attack, state->totalAttackPct);
        heroes[i].defense = applyPercentBonus(heroes[i].defense, state->totalDefensePct);
        heroes[i].maxHp = applyPercentBonus(heroes[i].maxHp, state->totalHpPct);
        heroes[i].hp = heroes[i].maxHp;
        heroes[i].speed += state->totalSpeedFlat;
        heroes[i].critRate = clampRate(heroes[i].critRate + state->totalCritFlat);
        heroes[i].dodgeRate = clampRate(heroes[i].dodgeRate + state->totalDodgeFlat);
    }
}

int formatSynergySummary(
    const SynergyState *state,
    char *buffer,
    int bufferSize
) {
    if (buffer == NULL || bufferSize <= 0) return 0;

    if (state == NULL || state->activeCount == 0) {
        return snprintf(buffer, (size_t)bufferSize, "Active Synergies: None");
    }

    int offset = snprintf(buffer, (size_t)bufferSize, "Active Synergies (%d): ", state->activeCount);
    if (offset < 0 || offset >= bufferSize) {
        return bufferSize - 1;
    }

    int printed = 0;
    for (int i = 0; i < MAX_SYNERGIES; i++) {
        if (!state->list[i].active) continue;

        int written = snprintf(
            buffer + offset,
            (size_t)(bufferSize - offset),
            "%s%s",
            (printed > 0) ? ", " : "",
            state->list[i].name
        );
        if (written < 0) break;
        offset += written;
        if (offset >= bufferSize) {
            return bufferSize - 1;
        }
        printed++;
    }

    return offset;
}