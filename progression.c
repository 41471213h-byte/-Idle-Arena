#include "progression.h"
#include "character.h"
#include <stdlib.h>

// Gacha system
int drawCard(Player *player) {

    if (player->characterCount >= MAX_CHARACTERS)
        return -1;

    if (player->tickets > 0) {

        player->tickets--;

    } else if (player->gold >= DRAW_COST) {

        player->gold -= DRAW_COST;

    } else {

        return -2;
    }

    int roll = rand() % 100;

    CharacterClass type =
        (CharacterClass)(rand() % 6);

    Rarity rarity;

    if (roll < 5)
        rarity = SSR;
    else if (roll < 30)
        rarity = SR;
    else
        rarity = R;

    Character card = createCharacter(type, rarity);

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

    if (index < 0 || index >= player->characterCount)
        return -1;

    Character *card = &player->collection[index];

    if (card->level >= MAX_LEVEL)
        return -2;

    int cost = getUpgradeCost(*card);

    if (player->gold < cost)
        return -3;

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