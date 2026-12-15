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
    double hpMult;
    double atkMult;
    double defMult;
    int spdBonus;
    int critBonus;
    int dodgeBonus;
} EnemyTemplate;

/* Stage 1–4：新手/邊境區（新增 Frontier Ranger，節奏循序漸進） */
static const EnemyTemplate POOL_STAGE_1_4[] = {
    { "Goblin",          NORMAL,  80, 15,  5, 12,  5, 10, 1, 1.00, 1.00, 1.00, 0, 0, 0 },
    { "Skeleton",        NORMAL, 120, 25, 10,  8, 10,  5, 1, 1.00, 1.00, 1.00, 0, 0, 0 },
    { "Dark Mage",       NORMAL,  90, 40,  3, 10, 15,  5, 1, 0.95, 1.04, 0.90, 0, 1, 0 },
    { "Stone Golem",     NORMAL, 200, 20, 25,  3,  5,  0, 1, 1.05, 0.95, 1.08, 0, 0, 0 },
    { "Frontier Ranger", NORMAL,  95, 22,  6, 14, 12, 11, 2, 0.96, 1.03, 0.92, 1, 1, 1 }
};

/* Stage 6–9：遺跡/亡靈區（新增 Crypt Acolyte，強化攻速與高防搭配） */
static const EnemyTemplate POOL_STAGE_6_9[] = {
    { "Skeleton",        NORMAL, 120, 25, 10,  8, 10,  5, 6, 1.02, 1.02, 1.00, 1, 1, 0 },
    { "Dark Mage",       NORMAL,  90, 40,  3, 10, 15,  5, 6, 0.96, 1.05, 0.92, 1, 1, 0 },
    { "Stone Golem",     NORMAL, 200, 20, 25,  3,  5,  0, 6, 1.06, 0.96, 1.10, 0, 0, 0 },
    { "Shadow Scout",    NORMAL,  95, 28,  6, 15, 16, 12, 6, 0.94, 1.05, 0.90, 2, 2, 1 },
    { "Crypt Acolyte",   NORMAL, 110, 34,  7, 11, 14,  6, 7, 0.98, 1.06, 0.95, 1, 2, 0 }
};

/* Stage 11–14：高溫/暗影區（新增 Magma Brute，解鎖 Werewolf 與 Dark Knight） */
static const EnemyTemplate POOL_STAGE_11_14[] = {
    { "Werewolf",        NORMAL, 130, 35,  8, 16, 20, 10, 11, 1.02, 1.05, 0.96, 1, 2, 1 },
    { "Dark Knight",     NORMAL, 180, 30, 18,  7, 15,  5, 11, 1.06, 1.00, 1.08, 0, 1, 0 },
    { "Dark Mage",       NORMAL,  90, 40,  3, 10, 15,  5, 11, 0.96, 1.06, 0.92, 1, 2, 0 },
    { "Stone Golem",     NORMAL, 200, 20, 25,  3,  5,  0, 11, 1.08, 0.96, 1.12, 0, 0, 0 },
    { "Magma Brute",     NORMAL, 210, 32, 20,  6, 10,  3, 12, 1.10, 1.02, 1.12, 0, 1, 0 }
};

/* Stage 16–19：深淵前哨區（新增 Abyssal Blade，高強度陣容為第 20 關暖身） */
static const EnemyTemplate POOL_STAGE_16_19[] = {
    { "Werewolf",        NORMAL, 130, 35,  8, 16, 20, 10, 16, 1.04, 1.06, 0.98, 2, 2, 1 },
    { "Dark Knight",     NORMAL, 180, 30, 18,  7, 15,  5, 16, 1.08, 1.03, 1.12, 1, 2, 0 },
    { "Abyss Warlock",   NORMAL, 105, 44,  6, 12, 18,  8, 16, 0.98, 1.08, 0.95, 1, 2, 1 },
    { "Iron Warden",     NORMAL, 220, 26, 28,  5,  8,  2, 16, 1.12, 0.98, 1.15, 0, 1, 0 },
    { "Abyssal Blade",   NORMAL, 135, 38, 11, 17, 22, 12, 17, 1.00, 1.08, 0.98, 2, 3, 1 }
};

static const EnemyTemplate BOSS_STAGE_5 = {
    "Orc Chief",      MINI_BOSS, 350,  45, 15,  8, 15, 5,  5, 1.00, 1.00, 1.00, 0, 0, 0
};

static const EnemyTemplate BOSS_STAGE_10 = {
    "Demon King",     BIG_BOSS,  800,  65, 25, 12, 20, 5, 10, 1.00, 1.00, 1.00, 0, 0, 0
};

static const EnemyTemplate BOSS_STAGE_15 = {
    "Fallen Knight",  MINI_BOSS, 500,  55, 22, 10, 20, 5, 15, 1.00, 1.00, 1.00, 0, 0, 0
};

static const EnemyTemplate BOSS_STAGE_20 = {
    "Ancient Dragon", BIG_BOSS,  1000, 75, 30, 10, 25, 5, 20, 1.00, 1.00, 1.00, 0, 0, 0
};

static double getStageScale(int stage) {
    return 1.0 + 0.08 * (double)(stage - 1);
}

static int clampInt(int val, int minVal, int maxVal) {
    if (val < minVal) {
        return minVal;
    }
    if (val > maxVal) {
        return maxVal;
    }
    return val;
}

static int scaleStatInt(int baseValue, double scale, double mult, int bonus, int minVal, int maxVal) {
    double raw = (double)baseValue * scale * mult + (double)bonus;
    int rounded = (int)(raw + 0.5);
    return clampInt(rounded, minVal, maxVal);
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
    e.maxHp = scaleStatInt(tpl->baseHp, scale, tpl->hpMult, 0, 1, 999999);
    e.hp = e.maxHp;
    e.attack = scaleStatInt(tpl->baseAtk, scale, tpl->atkMult, 0, 1, 999999);
    e.defense = scaleStatInt(tpl->baseDef, scale, tpl->defMult, 0, 0, 999999);

    /* 更細緻的數值曲線：隨關卡微幅提升速度、暴擊與閃避，並設定安全上限 */
    int stageSpdGain = (stage - 1) / 5;
    int stageCritGain = ((stage - 1) / 4) * 2;
    int stageDodgeGain = (stage - 1) / 6;

    e.speed = scaleStatInt(tpl->baseSpd, 1.0, 1.0, tpl->spdBonus + stageSpdGain, 1, 120);
    e.critRate = scaleStatInt(tpl->baseCrit, 1.0, 1.0, tpl->critBonus + stageCritGain, 0, 65);
    e.dodgeRate = scaleStatInt(tpl->baseDodge, 1.0, 1.0, tpl->dodgeBonus + stageDodgeGain, 0, 35);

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

static int selectNormalPool(int stage, const EnemyTemplate *outPool[16]) {
    const EnemyTemplate *src = NULL;
    int srcCount = 0;

    if (stage >= 1 && stage <= 4) {
        src = POOL_STAGE_1_4;
        srcCount = (int)(sizeof(POOL_STAGE_1_4) / sizeof(POOL_STAGE_1_4[0]));
    } else if (stage >= 6 && stage <= 9) {
        src = POOL_STAGE_6_9;
        srcCount = (int)(sizeof(POOL_STAGE_6_9) / sizeof(POOL_STAGE_6_9[0]));
    } else if (stage >= 11 && stage <= 14) {
        src = POOL_STAGE_11_14;
        srcCount = (int)(sizeof(POOL_STAGE_11_14) / sizeof(POOL_STAGE_11_14[0]));
    } else if (stage >= 16 && stage <= 19) {
        src = POOL_STAGE_16_19;
        srcCount = (int)(sizeof(POOL_STAGE_16_19) / sizeof(POOL_STAGE_16_19[0]));
    } else {
        return 0;
    }

    int count = 0;
    for (int i = 0; i < srcCount && count < 16; i++) {
        if (stage >= src[i].minStage) {
            outPool[count++] = &src[i];
        }
    }
    return count;
}

static const EnemyTemplate *findTemplateByName(const char *name) {
    const EnemyTemplate *pools[] = {
        POOL_STAGE_1_4, POOL_STAGE_6_9, POOL_STAGE_11_14, POOL_STAGE_16_19
    };
    const int counts[] = {
        (int)(sizeof(POOL_STAGE_1_4) / sizeof(POOL_STAGE_1_4[0])),
        (int)(sizeof(POOL_STAGE_6_9) / sizeof(POOL_STAGE_6_9[0])),
        (int)(sizeof(POOL_STAGE_11_14) / sizeof(POOL_STAGE_11_14[0])),
        (int)(sizeof(POOL_STAGE_16_19) / sizeof(POOL_STAGE_16_19[0]))
    };

    for (int p = 0; p < 4; p++) {
        for (int i = 0; i < counts[p]; i++) {
            if (strcmp(pools[p][i].name, name) == 0) {
                return &pools[p][i];
            }
        }
    }
    return NULL;
}

/* 保底/固定特色陣容：在各階段前哨關（4, 9, 14, 19）提供有主題性的固定組合 */
static int generatePresetEncounter(int stage, Enemy enemies[TEAM_SIZE], int maxSpawn) {
    const char *presetNames[3] = { NULL, NULL, NULL };
    int presetCount = 0;

    if (stage == 4) {
        presetNames[0] = "Stone Golem";
        presetNames[1] = "Dark Mage";
        presetCount = 2;
    } else if (stage == 9) {
        presetNames[0] = "Stone Golem";
        presetNames[1] = "Crypt Acolyte";
        presetNames[2] = "Shadow Scout";
        presetCount = 3;
    } else if (stage == 14) {
        presetNames[0] = "Magma Brute";
        presetNames[1] = "Dark Knight";
        presetNames[2] = "Werewolf";
        presetCount = 3;
    } else if (stage == 19) {
        presetNames[0] = "Iron Warden";
        presetNames[1] = "Abyss Warlock";
        presetNames[2] = "Abyssal Blade";
        presetCount = 3;
    } else {
        return 0;
    }

    if (presetCount > maxSpawn) {
        presetCount = maxSpawn;
    }

    int spawned = 0;
    for (int i = 0; i < presetCount; i++) {
        const EnemyTemplate *tpl = findTemplateByName(presetNames[i]);
        if (tpl != NULL) {
            enemies[spawned++] = buildEnemyFromTemplate(tpl, stage);
        }
    }
    return spawned;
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

    int maxSpawn = (TEAM_SIZE < 3) ? TEAM_SIZE : 3;

    /* 特定前哨關卡先套用保底/固定特色陣容 */
    int presetSpawned = generatePresetEncounter(stage, enemies, maxSpawn);
    if (presetSpawned > 0) {
        return presetSpawned;
    }

    const EnemyTemplate *available[16];
    int availableCount = selectNormalPool(stage, available);
    if (availableCount == 0) {
        return 0;
    }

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