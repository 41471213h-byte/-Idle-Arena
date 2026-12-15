#include "battle.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int clampPercent(int value) {
    if (value < 0) return 0;
    if (value > 100) return 100;
    return value;
}

static int calculateScaledDamage(
    int attack,
    int defense,
    int critRate,
    int dodgeRate,
    float multiplier
) {
    int dodge = clampPercent(dodgeRate);
    int crit = clampPercent(critRate);

    if (dodge > 0 && (rand() % 100) < dodge) {
        return 0;
    }

    int baseDamage = attack - defense;
    if (baseDamage < 1) {
        baseDamage = 1;
    }

    int scaled = (int)((float)baseDamage * multiplier + 0.5f);
    if (scaled < 1) {
        scaled = 1;
    }

    if (crit > 0 && (rand() % 100) < crit) {
        scaled *= 2;
    }

    return scaled;
}

int calculateDamage(
    int attack,
    int defense,
    int critRate,
    int dodgeRate
) {
    return calculateScaledDamage(attack, defense, critRate, dodgeRate, 1.0f);
}

static int hasAliveHero(const BattleState *battle) {
    for (int i = 0; i < battle->heroCount; i++) {
        if (battle->heroes[i].hp > 0) {
            return 1;
        }
    }
    return 0;
}

static int hasAliveEnemy(const BattleState *battle) {
    for (int i = 0; i < battle->enemyCount; i++) {
        if (battle->enemies[i].hp > 0) {
            return 1;
        }
    }
    return 0;
}

static int findRandomAliveHero(const BattleState *battle) {
    int alive[TEAM_SIZE];
    int count = 0;

    for (int i = 0; i < battle->heroCount; i++) {
        if (battle->heroes[i].hp > 0) {
            alive[count++] = i;
        }
    }

    if (count == 0) return -1;
    return alive[rand() % count];
}

static int findLowestHpAliveHero(const BattleState *battle) {
    int best = -1;
    for (int i = 0; i < battle->heroCount; i++) {
        if (battle->heroes[i].hp > 0) {
            if (best == -1 || battle->heroes[i].hp < battle->heroes[best].hp) {
                best = i;
            }
        }
    }
    return best;
}

static int findRandomAliveEnemy(const BattleState *battle) {
    int alive[TEAM_SIZE];
    int count = 0;

    for (int i = 0; i < battle->enemyCount; i++) {
        if (battle->enemies[i].hp > 0) {
            alive[count++] = i;
        }
    }

    if (count == 0) return -1;
    return alive[rand() % count];
}

static int findLowestHpAliveEnemy(const BattleState *battle) {
    int best = -1;
    for (int i = 0; i < battle->enemyCount; i++) {
        if (battle->enemies[i].hp > 0) {
            if (best == -1 || battle->enemies[i].hp < battle->enemies[best].hp) {
                best = i;
            }
        }
    }
    return best;
}

static int compareTurnUnits(const BattleTurnUnit *a, const BattleTurnUnit *b) {
    // 1. 速度高者優先
    if (a->speed != b->speed) {
        return (a->speed > b->speed) ? -1 : 1;
    }
    // 2. 同速時我方(side == 0)優先
    if (a->side != b->side) {
        return (a->side < b->side) ? -1 : 1;
    }
    // 3. 再依陣列索引由小到大排序
    if (a->index != b->index) {
        return (a->index < b->index) ? -1 : 1;
    }
    return 0;
}

static void buildTurnQueue(BattleState *battle) {
    battle->turnCount = 0;
    battle->turnCursor = 0;

    for (int i = 0; i < battle->heroCount; i++) {
        if (battle->heroes[i].hp > 0) {
            battle->turnQueue[battle->turnCount].side = 0;
            battle->turnQueue[battle->turnCount].index = i;
            battle->turnQueue[battle->turnCount].speed = battle->heroes[i].speed;
            battle->turnCount++;
        }
    }

    for (int i = 0; i < battle->enemyCount; i++) {
        if (battle->enemies[i].hp > 0) {
            battle->turnQueue[battle->turnCount].side = 1;
            battle->turnQueue[battle->turnCount].index = i;
            battle->turnQueue[battle->turnCount].speed = battle->enemies[i].speed;
            battle->turnCount++;
        }
    }

    // 插入排序確保順序穩定
    for (int i = 1; i < battle->turnCount; i++) {
        BattleTurnUnit key = battle->turnQueue[i];
        int j = i - 1;
        while (j >= 0 && compareTurnUnits(&battle->turnQueue[j], &key) > 0) {
            battle->turnQueue[j + 1] = battle->turnQueue[j];
            j--;
        }
        battle->turnQueue[j + 1] = key;
    }
}

static int applyDamageToHero(BattleState *battle, int heroIdx, int rawDamage) {
    if (heroIdx < 0 || heroIdx >= battle->heroCount || battle->heroes[heroIdx].hp <= 0) {
        return 0;
    }

    int finalDamage = rawDamage;
    if (finalDamage > 0 && battle->heroShield[heroIdx]) {
        finalDamage = (finalDamage + 1) / 2;
        if (finalDamage < 1) {
            finalDamage = 1;
        }
    }

    battle->heroes[heroIdx].hp -= finalDamage;
    if (battle->heroes[heroIdx].hp < 0) {
        battle->heroes[heroIdx].hp = 0;
    }

    return finalDamage;
}

static int applyDamageToEnemy(BattleState *battle, int enemyIdx, int rawDamage) {
    if (enemyIdx < 0 || enemyIdx >= battle->enemyCount || battle->enemies[enemyIdx].hp <= 0) {
        return 0;
    }

    Enemy *target = &battle->enemies[enemyIdx];
    target->hp -= rawDamage;
    if (target->hp < 0) {
        target->hp = 0;
    }

    // 大 Boss 首次 HP < 50% 時進入狂暴模式，攻擊力提高 50%（不可重複疊加）
    if (target->type == BIG_BOSS &&
        target->hp > 0 &&
        !battle->enemyEnraged[enemyIdx] &&
        target->hp * 2 < target->maxHp) {
        battle->enemyEnraged[enemyIdx] = 1;
        target->attack = (int)((float)target->attack * 1.5f + 0.5f);
    }

    return rawDamage;
}

static void executeHeroAction(BattleState *battle, int heroIdx) {
    Character *hero = &battle->heroes[heroIdx];
    int useSkill = (battle->round % 3 == 0);

    // GUARDIAN 護盾持續至下一次自身行動開始
    if (hero->classType == GUARDIAN && battle->heroShield[heroIdx]) {
        battle->heroShield[heroIdx] = 0;
    }

    battle->attackerSide = 0;
    battle->attackerIndex = heroIdx;
    battle->targetIndex = -1;
    battle->lastDamage = 0;

    if (!useSkill) {
        int targetIdx = findRandomAliveEnemy(battle);
        if (targetIdx == -1) return;

        Enemy *target = &battle->enemies[targetIdx];
        int dmg = calculateDamage(hero->attack, target->defense, hero->critRate, target->dodgeRate);
        applyDamageToEnemy(battle, targetIdx, dmg);

        battle->targetIndex = targetIdx;
        battle->lastDamage = dmg;

        if (dmg == 0) {
            snprintf(battle->log, sizeof(battle->log),
                     "[R%d] %s attacks %s, but missed!",
                     battle->round, hero->name, target->name);
        } else {
            snprintf(battle->log, sizeof(battle->log),
                     "[R%d] %s attacks %s for %d damage.",
                     battle->round, hero->name, target->name, dmg);
        }
        return;
    }

    // 職業技能（每 3 回合觸發一次）
    switch (hero->classType) {
        case WARRIOR: {
            int targetIdx = findRandomAliveEnemy(battle);
            if (targetIdx == -1) return;

            Enemy *target = &battle->enemies[targetIdx];
            int dmg = calculateScaledDamage(
                hero->attack, target->defense, hero->critRate, target->dodgeRate, 1.8f
            );
            applyDamageToEnemy(battle, targetIdx, dmg);

            battle->targetIndex = targetIdx;
            battle->lastDamage = dmg;

            if (dmg == 0) {
                snprintf(battle->log, sizeof(battle->log),
                         "[R%d] %s uses Power Slash on %s, but missed!",
                         battle->round, hero->name, target->name);
            } else {
                snprintf(battle->log, sizeof(battle->log),
                         "[R%d] %s uses Power Slash on %s for %d damage!",
                         battle->round, hero->name, target->name, dmg);
            }
            break;
        }

        case MAGE: {
            int totalDmg = 0;
            int hitCount = 0;
            int firstTarget = -1;

            for (int i = 0; i < battle->enemyCount; i++) {
                if (battle->enemies[i].hp <= 0) continue;
                if (firstTarget == -1) firstTarget = i;

                Enemy *target = &battle->enemies[i];
                int dmg = calculateScaledDamage(
                    hero->attack, target->defense, hero->critRate, target->dodgeRate, 1.2f
                );
                applyDamageToEnemy(battle, i, dmg);
                totalDmg += dmg;
                if (dmg > 0) hitCount++;
            }

            battle->targetIndex = firstTarget;
            battle->lastDamage = totalDmg;

            snprintf(battle->log, sizeof(battle->log),
                     "[R%d] %s casts Fireball! Hit %d enemies for %d total damage.",
                     battle->round, hero->name, hitCount, totalDmg);
            break;
        }

        case ASSASSIN: {
            int targetIdx = findLowestHpAliveEnemy(battle);
            if (targetIdx == -1) return;

            Enemy *target = &battle->enemies[targetIdx];
            // 必定暴擊 (critRate = 100)，但仍可被閃避
            int dmg = calculateScaledDamage(
                hero->attack, target->defense, 100, target->dodgeRate, 1.0f
            );
            applyDamageToEnemy(battle, targetIdx, dmg);

            battle->targetIndex = targetIdx;
            battle->lastDamage = dmg;

            if (dmg == 0) {
                snprintf(battle->log, sizeof(battle->log),
                         "[R%d] %s uses Fatal Strike on %s, but missed!",
                         battle->round, hero->name, target->name);
            } else {
                snprintf(battle->log, sizeof(battle->log),
                         "[R%d] %s uses Fatal Strike on %s for %d CRIT damage!",
                         battle->round, hero->name, target->name, dmg);
            }
            break;
        }

        case GUARDIAN: {
            battle->heroShield[heroIdx] = 1;
            battle->targetIndex = heroIdx;
            battle->lastDamage = 0;

            snprintf(battle->log, sizeof(battle->log),
                     "[R%d] %s activates Iron Shield! Incoming damage halved.",
                     battle->round, hero->name);
            break;
        }

        case ARCHER: {
            int targetIdx = findRandomAliveEnemy(battle);
            if (targetIdx == -1) return;

            int totalDmg = 0;
            int lastTarget = targetIdx;

            for (int shot = 0; shot < 2; shot++) {
                if (battle->enemies[targetIdx].hp <= 0) {
                    targetIdx = findRandomAliveEnemy(battle);
                    if (targetIdx == -1) break;
                }
                Enemy *target = &battle->enemies[targetIdx];
                int dmg = calculateScaledDamage(
                    hero->attack, target->defense, hero->critRate, target->dodgeRate, 0.8f
                );
                applyDamageToEnemy(battle, targetIdx, dmg);
                totalDmg += dmg;
                lastTarget = targetIdx;
            }

            battle->targetIndex = lastTarget;
            battle->lastDamage = totalDmg;

            snprintf(battle->log, sizeof(battle->log),
                     "[R%d] %s fires Double Shot for %d total damage!",
                     battle->round, hero->name, totalDmg);
            break;
        }

        case PRIEST: {
            int healedAllies = 0;
            int totalHeal = 0;

            for (int i = 0; i < battle->heroCount; i++) {
                if (battle->heroes[i].hp <= 0) continue;

                int healAmount = (int)((float)battle->heroes[i].maxHp * 0.2f + 0.5f);
                if (healAmount < 1) healAmount = 1;

                int before = battle->heroes[i].hp;
                battle->heroes[i].hp += healAmount;
                if (battle->heroes[i].hp > battle->heroes[i].maxHp) {
                    battle->heroes[i].hp = battle->heroes[i].maxHp;
                }

                totalHeal += (battle->heroes[i].hp - before);
                healedAllies++;
            }

            battle->targetIndex = -1;
            battle->lastDamage = 0;

            snprintf(battle->log, sizeof(battle->log),
                     "[R%d] %s casts Holy Healing! Restored %d HP across %d allies.",
                     battle->round, hero->name, totalHeal, healedAllies);
            break;
        }
    }
}

static void executeEnemyAction(BattleState *battle, int enemyIdx) {
    Enemy *enemy = &battle->enemies[enemyIdx];
    int useSkill = (battle->round % 3 == 0);

    battle->attackerSide = 1;
    battle->attackerIndex = enemyIdx;
    battle->targetIndex = -1;
    battle->lastDamage = 0;

    // 大 Boss：每 3 回合施放全體攻擊
    if (enemy->type == BIG_BOSS && useSkill) {
        int totalDmg = 0;
        int hitCount = 0;
        int firstTarget = -1;

        for (int i = 0; i < battle->heroCount; i++) {
            if (battle->heroes[i].hp <= 0) continue;
            if (firstTarget == -1) firstTarget = i;

            Character *target = &battle->heroes[i];
            int rawDmg = calculateDamage(
                enemy->attack, target->defense, enemy->critRate, target->dodgeRate
            );
            int finalDmg = applyDamageToHero(battle, i, rawDmg);
            totalDmg += finalDmg;
            if (finalDmg > 0) hitCount++;
        }

        battle->targetIndex = firstTarget;
        battle->lastDamage = totalDmg;

        snprintf(battle->log, sizeof(battle->log),
                 "[R%d] %s%s unleashes AoE Attack! Hit %d heroes for %d total damage.",
                 battle->round, enemy->name,
                 battle->enemyEnraged[enemyIdx] ? " [ENRAGED]" : "",
                 hitCount, totalDmg);
        return;
    }

    // 決定單體目標：Dark Mage 優先攻擊剩餘 HP 最低的角色，其餘隨機
    int targetIdx = (strcmp(enemy->name, "Dark Mage") == 0)
        ? findLowestHpAliveHero(battle)
        : findRandomAliveHero(battle);

    if (targetIdx == -1) return;

    Character *target = &battle->heroes[targetIdx];

    // 小 Boss：每 3 回合施放 Heavy Strike（2 倍基礎傷害）
    if (enemy->type == MINI_BOSS && useSkill) {
        int rawDmg = calculateScaledDamage(
            enemy->attack, target->defense, enemy->critRate, target->dodgeRate, 2.0f
        );
        int finalDmg = applyDamageToHero(battle, targetIdx, rawDmg);

        battle->targetIndex = targetIdx;
        battle->lastDamage = finalDmg;

        if (finalDmg == 0) {
            snprintf(battle->log, sizeof(battle->log),
                     "[R%d] %s uses Heavy Strike on %s, but missed!",
                     battle->round, enemy->name, target->name);
        } else {
            snprintf(battle->log, sizeof(battle->log),
                     "[R%d] %s uses Heavy Strike on %s for %d damage!",
                     battle->round, enemy->name, target->name, finalDmg);
        }
        return;
    }

    // 普通攻擊
    int rawDmg = calculateDamage(
        enemy->attack, target->defense, enemy->critRate, target->dodgeRate
    );
    int finalDmg = applyDamageToHero(battle, targetIdx, rawDmg);

    battle->targetIndex = targetIdx;
    battle->lastDamage = finalDmg;

    if (finalDmg == 0) {
        snprintf(battle->log, sizeof(battle->log),
                 "[R%d] %s attacks %s, but missed!",
                 battle->round, enemy->name, target->name);
    } else {
        snprintf(battle->log, sizeof(battle->log),
                 "[R%d] %s%s attacks %s for %d damage.",
                 battle->round, enemy->name,
                 battle->enemyEnraged[enemyIdx] ? " [ENRAGED]" : "",
                 target->name, finalDmg);
    }
}

static void evaluateBattleOutcome(BattleState *battle) {
    if (!hasAliveEnemy(battle)) {
        battle->result = BATTLE_WIN;
        snprintf(battle->log, sizeof(battle->log),
                 "[R%d] Victory! All enemies defeated.", battle->round);
    } else if (!hasAliveHero(battle)) {
        battle->result = BATTLE_LOSE;
        snprintf(battle->log, sizeof(battle->log),
                 "[R%d] Defeat! All heroes have fallen.", battle->round);
    }
}

void initBattle(
    BattleState *battle,
    const Player *player,
    const Enemy enemies[],
    int enemyCount
) {
    if (battle == NULL) return;

    memset(battle, 0, sizeof(BattleState));
    battle->result = BATTLE_IDLE;
    battle->attackerSide = -1;
    battle->attackerIndex = -1;
    battle->targetIndex = -1;

    // 複製玩家隊伍角色（不修改原始 player->collection）
    if (player != NULL) {
        for (int i = 0; i < TEAM_SIZE; i++) {
            int idx = player->team[i];
            if (idx >= 0 && idx < player->characterCount && idx < MAX_CHARACTERS) {
                battle->heroes[battle->heroCount] = player->collection[idx];
                battle->heroes[battle->heroCount].hp = battle->heroes[battle->heroCount].maxHp;
                battle->heroCount++;
            }
        }
    }

    // 複製敵方陣容
    if (enemies != NULL && enemyCount > 0) {
        int count = (enemyCount > TEAM_SIZE) ? TEAM_SIZE : enemyCount;
        for (int i = 0; i < count; i++) {
            battle->enemies[i] = enemies[i];
            battle->enemies[i].hp = battle->enemies[i].maxHp;
        }
        battle->enemyCount = count;
    }

    if (battle->heroCount == 0) {
        battle->result = BATTLE_LOSE;
        snprintf(battle->log, sizeof(battle->log), "Battle failed to start: no heroes in team.");
        return;
    }

    if (battle->enemyCount == 0) {
        battle->result = BATTLE_WIN;
        snprintf(battle->log, sizeof(battle->log), "Battle ended immediately: no enemies.");
        return;
    }

    battle->round = 1;
    battle->result = BATTLE_RUNNING;
    buildTurnQueue(battle);
    snprintf(battle->log, sizeof(battle->log), "Battle started! Round 1.");
}

void updateBattle(
    BattleState *battle,
    float deltaTime
) {
    if (battle == NULL || battle->result != BATTLE_RUNNING) {
        return;
    }

    if (deltaTime > 0.0f) {
        battle->elapsed += deltaTime;
    }

    if (battle->elapsed < BATTLE_ACTION_INTERVAL) {
        return;
    }

    // 每次呼叫最多推進一個單位行動，避免掉幀時跳過動畫
    battle->elapsed = 0.0f;

    while (1) {
        // 本回合所有單位皆已行動，進入下一回合
        if (battle->turnCursor >= battle->turnCount) {
            battle->round++;
            if (battle->round > BATTLE_MAX_ROUNDS) {
                battle->result = BATTLE_LOSE;
                battle->attackerSide = -1;
                battle->attackerIndex = -1;
                battle->targetIndex = -1;
                battle->lastDamage = 0;
                snprintf(battle->log, sizeof(battle->log),
                         "Defeat! Exceeded %d rounds limit.", BATTLE_MAX_ROUNDS);
                return;
            }
            buildTurnQueue(battle);
            if (battle->turnCount == 0) {
                evaluateBattleOutcome(battle);
                return;
            }
        }

        BattleTurnUnit unit = battle->turnQueue[battle->turnCursor++];

        // 跳過在排隊期間已死亡的單位
        if (unit.side == 0) {
            if (battle->heroes[unit.index].hp <= 0) {
                continue;
            }
            executeHeroAction(battle, unit.index);
        } else {
            if (battle->enemies[unit.index].hp <= 0) {
                continue;
            }
            executeEnemyAction(battle, unit.index);
        }

        battle->actionSerial++;
        evaluateBattleOutcome(battle);
        return;
    }
}

BattleResult getBattleResult(const BattleState *battle) {
    if (battle == NULL) {
        return BATTLE_IDLE;
    }
    return battle->result;
}