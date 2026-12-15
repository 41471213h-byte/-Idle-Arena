#ifndef BATTLE_H
#define BATTLE_H

#include "game.h"

#define BATTLE_MAX_ROUNDS 100
#define BATTLE_ACTION_INTERVAL 0.8f
#define BATTLE_MAX_UNITS (TEAM_SIZE * 2)

typedef enum {
    BATTLE_IDLE,
    BATTLE_RUNNING,
    BATTLE_WIN,
    BATTLE_LOSE
} BattleResult;

typedef struct {
    int side;   // 0: hero, 1: enemy
    int index;  // index in heroes[] or enemies[]
    int speed;
} BattleTurnUnit;

typedef struct {
    Character heroes[TEAM_SIZE];
    Enemy enemies[TEAM_SIZE];

    int heroCount;
    int enemyCount;
    int round;

    float elapsed;
    BattleResult result;

    char log[256];

    int attackerSide;
    int attackerIndex;
    int targetIndex;
    int lastDamage;
    int actionSerial;

    int heroShield[TEAM_SIZE];
    int enemyEnraged[TEAM_SIZE];

    // 內部回合佇列控制欄位
    BattleTurnUnit turnQueue[BATTLE_MAX_UNITS];
    int turnCount;
    int turnCursor;
} BattleState;

void initBattle(
    BattleState *battle,
    const Player *player,
    const Enemy enemies[],
    int enemyCount
);

void updateBattle(
    BattleState *battle,
    float deltaTime
);

int calculateDamage(
    int attack,
    int defense,
    int critRate,
    int dodgeRate
);

BattleResult getBattleResult(
    const BattleState *battle
);

#endif /* BATTLE_H */