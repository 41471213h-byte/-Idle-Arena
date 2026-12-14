#ifndef ENEMY_H
#define ENEMY_H

#include "game.h"

#ifndef MAX_STAGES
#define MAX_STAGES 20
#endif

EnemyType getStageType(int stage);
int generateEnemies(int stage, Enemy enemies[TEAM_SIZE]);
int getEnemyPower(Enemy enemy);
const char *getEnemySkillName(Enemy enemy);

#endif /* ENEMY_H */