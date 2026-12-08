#include "progression.h"
#include <stdlib.h>
#include <string.h>

// Character names
static const char *names[] = {
    "Warrior",
    "Mage",
    "Assassin",
    "Guardian",
    "Archer",
    "Priest"
};

// HP, ATK, DEF, SPD, CRIT, DODGE
static const int baseStats[6][6] = {
    {150, 25, 10,  8, 10,  5},
    { 80, 45,  3, 10, 15,  5},
    { 90, 35,  5, 18, 30, 15},
    {220, 15, 20,  5,  5,  3},
    {100, 30,  6, 14, 20, 10},
    {110, 15,  8,  9,  5,  5}
};

// Gacha system
int drawCard(Player *player) {

    if (player->characterCount >= MAX_CHARACTERS) {
        return -1;
    }

    if (player->tickets > 0) {
        player->tickets--;
    }
    else if (player->gold >= DRAW_COST) {
        player->gold -= DRAW_COST;
    }
    else {
        return -2;
    }

    int roll = rand() % 100;
    int type = rand() % 6;

    Rarity rarity;
    float multiplier;

    if (roll < 5) {
        rarity = SSR;
        multiplier = 1.6f;
    }
    else if (roll < 30) {
        rarity = SR;
        multiplier = 1.3f;
    }
    else {
        rarity = R;
        multiplier = 1.0f;
    }

    Character card = {0};

    strcpy(card.name, names[type]);

    card.classType = (CharacterClass)type;
    card.rarity = rarity;
    card.level = 1;

    card.maxHp = (int)(baseStats[type][0] * multiplier);
    card.hp = card.maxHp;

    card.attack = (int)(baseStats[type][1] * multiplier);
    card.defense = (int)(baseStats[type][2] * multiplier);

    card.speed = baseStats[type][3];
    card.critRate = baseStats[type][4];
    card.dodgeRate = baseStats[type][5];

    int index = player->characterCount;

    player->collection[index] = card;
    player->characterCount++;

    return index;
}

// Upgrade cost
int getUpgradeCost(Character character) {
    return character.level * 100;
}

// Character upgrade
int upgradeCharacter(Player *player, int index) {

    if (index < 0 || index >= player->characterCount) {
        return -1;
    }

    Character *card = &player->collection[index];

    if (card->level >= MAX_LEVEL) {
        return -2;
    }

    int cost = getUpgradeCost(*card);

    if (player->gold < cost) {
        return -3;
    }

    player->gold -= cost;

    card->level++;
    card->maxHp += 20;
    card->attack += 5;
    card->defense += 2;
    card->speed += 1;

    card->hp = card->maxHp;

    return 1;
}

// Player level-up system
void checkLevelUp(Player *player) {

    while (player->exp >= player->level * 100) {

        player->exp -= player->level * 100;
        player->level++;
        player->gold += 100;
    }
}

// Battle reward system
void giveReward(Player *player, EnemyType type) {

    switch (type) {

        case NORMAL:
            player->gold += 50;
            player->exp += 20;
            break;

        case MINI_BOSS:
            player->gold += 250;
            player->exp += 100;
            player->tickets++;
            break;

        case BIG_BOSS:
            player->gold += 500;
            player->exp += 250;
            player->tickets += 3;
            break;
    }

    checkLevelUp(player);
}