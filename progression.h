#ifndef PROGRESSION_H
#define PROGRESSION_H

#include "game.h"

#define DRAW_COST 200
#define MAX_LEVEL 50

int drawCard(Player *player);

int upgradeCharacter(Player *player, int index);

int getUpgradeCost(Character character);

void giveReward(Player *player, EnemyType type);

void checkLevelUp(Player *player);

#endif