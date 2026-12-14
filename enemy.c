#include "enemy.h"
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *name;
    EnemyType type;
    int baseHp;
    int baseAtk;
    int baseDef;
    int baseSpd;
    int baseCrit;
    int baseDodge;
    int minStage;
} EnemyTemplate;

static const EnemyTemplate NORMAL_POOL[] = {
    { "Goblin",      NORMAL, 80,  15, 5,  12, 5,  10, 1  },
    { "Skeleton",    NORMAL, 120, 25, 10, 8,  10, 5,  1  },
    { "Dark Mage",   NORMAL, 90,  40, 3,  10, 15, 5,  1  },
    { "Stone Golem", NORMAL, 200, 20, 25, 3,  5,  0,  1  },
    { "Werewolf",    NORMAL, 130, 35, 8,  16, 20, 10, 11 },
    { "Dark Knight", NORMAL, 180, 30, 18, 7,  15, 5,  11 }
};

static const EnemyTemplate BOSS_STAGE_5 = {
    "Orc Chief",      MINI_BOSS, 350,  45, 15, 8,  15, 5, 5
};

static const EnemyTemplate BOSS_STAGE_10 = {
    "Demon King",     BIG_BOSS,  800,  65, 25, 12, 20, 5, 10
};

static const EnemyTemplate BOSS_STAGE_15 = {
    "Fallen Knight",  MINI_BOSS, 500,  55, 22, 10, 20, 5, 15
};

static const EnemyTemplate BOSS_STAGE_20 = {
    "Ancient Dragon", BIG_BOSS,  1000, 75, 30, 10, 25, 5, 20
};

static double getStageScale(int stage) {
    return 1.0 + 0.08 * (double)(stage - 1);
}

static int scaleStat(int baseValue, double scale) {
    double scaled = (double)baseValue * scale;
    int result = (int)(scaled + 0.5);
    return (result < 1) ? 1 : result;
}

static Enemy buildEnemyFromTemplate(const EnemyTemplate *tpl, int stage) {
    Enemy e;
    memset(&e, 0, sizeof(Enemy));

    double scale = getStageScale(stage);

    if (tpl->name != NULL) {
        strncpy(e.name, tpl->name, sizeof(e.name) - 1);
        e.name[sizeof(e.name) - 1] = '\0';
    }

    e.type = tpl->type;
    e.maxHp = scaleStat(tpl->baseHp, scale);
    e.hp = e.maxHp;
    e.attack = scaleStat(tpl->baseAtk, scale);
    e.defense = scaleStat(tpl->baseDef, scale);

    e.speed = tpl->baseSpd;
    e.critRate = tpl->baseCrit;
    e.dodgeRate  = tpl->baseDodge;

    return e;
}

EnemyType getStageType(int stage) {
    if (stage == 10 || stage == 20) {
        return BIG_BOSS;
    }
    if (stage == 5 || stage == 15) {
        return MINI_BOSS;
    }
    return NORMAL;
}

int generateEnemies(int stage, Enemy enemies[TEAM_SIZE]) {
    if (stage < 1 || stage > MAX_STAGES || enemies == NULL || TEAM_SIZE <= 0) {
        return 0;
    }

    EnemyType stageType = getStageType(stage);

    if (stageType == MINI_BOSS || stageType == BIG_BOSS) {
        const EnemyTemplate *bossTpl = NULL;
        if (stage == 5) {
            bossTpl = &BOSS_STAGE_5;
        } else if (stage == 10) {
            bossTpl = &BOSS_STAGE_10;
        } else if (stage == 15) {
            bossTpl = &BOSS_STAGE_15;
        } else if (stage == 20) {
            bossTpl = &BOSS_STAGE_20;
        }

        if (bossTpl == NULL) {
            return 0;
        }

        enemies[0] = buildEnemyFromTemplate(bossTpl, stage);
        return 1;
    }

    int poolCount = (int)(sizeof(NORMAL_POOL) / sizeof(NORMAL_POOL[0]));
    const EnemyTemplate *available[16];
    int availableCount = 0;

    for (int i = 0; i < poolCount && availableCount < 16; i++) {
        if (stage >= NORMAL_POOL[i].minStage) {
            available[availableCount++] = &NORMAL_POOL[i];
        }
    }

    if (availableCount == 0) {
        return 0;
    }

    int maxSpawn = (TEAM_SIZE < 3) ? TEAM_SIZE : 3;
    int count = (rand() % maxSpawn) + 1;

    for (int i = 0; i < count; i++) {
        int idx = rand() % availableCount;
        enemies[i] = buildEnemyFromTemplate(available[idx], stage);
    }

    return count;
}

int getEnemyPower(Enemy enemy) {
    double power = (double)enemy.maxHp * 0.5
                 + (double)enemy.attack * 4.0
                 + (double)enemy.defense * 3.0
                 + (double)enemy.speed * 2.0
                 + (double)enemy.critRate * 1.5
                 + (double)enemy.dodgeRate * 1.5;
    return (int)(power + 0.5);
}

const char *getEnemySkillName(Enemy enemy) {
    if (enemy.type == BIG_BOSS) {
        return "Enrage";
    }
    if (enemy.type == MINI_BOSS) {
        return "Heavy Strike";
    }
    return "Normal Attack";
}