#include "character.h"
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

// Create character
Character createCharacter(CharacterClass type, Rarity rarity) {

    Character card = {0};

    if (type < WARRIOR || type > PRIEST)
        type = WARRIOR;

    if (rarity < R || rarity > SSR)
        rarity = R;

    int multiplier = 100;

    if (rarity == SR)
        multiplier = 130;
    else if (rarity == SSR)
        multiplier = 160;

    strcpy(card.name, names[type]);

    card.classType = type;
    card.rarity = rarity;
    card.level = 1;

    card.maxHp = baseStats[type][0] * multiplier / 100;
    card.hp = card.maxHp;

    card.attack = baseStats[type][1] * multiplier / 100;
    card.defense = baseStats[type][2] * multiplier / 100;

    card.speed = baseStats[type][3];
    card.critRate = baseStats[type][4];
    card.dodgeRate = baseStats[type][5];

    return card;
}

// Initialize starter characters
void initCharacters(Player *player) {

    if (player->characterCount != 0)
        return;

    player->collection[0] = createCharacter(WARRIOR, R);

    player->collection[1] = createCharacter(MAGE, R);

    player->collection[2] = createCharacter(GUARDIAN, R);

    player->characterCount = 3;

    player->team[0] = 0;
    player->team[1] = 1;
    player->team[2] = 2;
}

// Check whether character is already in team
int isInTeam(const Player *player, int index) {

    if (index < 0 || index >= player->characterCount)
        return 0;

    for (int i = 0; i < TEAM_SIZE; i++) {

        if (player->team[i] == index)
            return 1;
    }

    return 0;
}

// Set team member
int setTeamMember(Player *player, int slot, int index) {

    if (slot < 0 || slot >= TEAM_SIZE)
        return -1;

    if (index < 0 || index >= player->characterCount)
        return -2;

    for (int i = 0; i < TEAM_SIZE; i++) {

        if (i != slot && player->team[i] == index)
            return -3;
    }

    player->team[slot] = index;

    return 1;
}

// Remove team member
int removeTeamMember(Player *player, int slot) {

    if (slot < 0 || slot >= TEAM_SIZE)
        return -1;

    player->team[slot] = -1;

    return 1;
}

// Count team members
int getTeamCount(const Player *player) {

    int count = 0;

    for (int i = 0; i < TEAM_SIZE; i++) {

        if (player->team[i] >= 0 &&
            player->team[i] < player->characterCount)
            count++;
    }

    return count;
}

// Calculate character combat power
int getCombatPower(Character character) {

    return character.maxHp / 5
         + character.attack * 3
         + character.defense * 2
         + character.speed * 2
         + character.critRate
         + character.dodgeRate;
}

// Calculate team combat power
int getTeamPower(const Player *player) {

    int total = 0;

    for (int i = 0; i < TEAM_SIZE; i++) {

        int index = player->team[i];

        if (index >= 0 &&
            index < player->characterCount) {

            total += getCombatPower(
                player->collection[index]
            );
        }
    }

    return total;
}

// Character skill name
const char *getSkillName(CharacterClass type) {

    switch (type) {

        case WARRIOR:
            return "Power Slash";

        case MAGE:
            return "Fireball";

        case ASSASSIN:
            return "Fatal Strike";

        case GUARDIAN:
            return "Iron Shield";

        case ARCHER:
            return "Double Shot";

        case PRIEST:
            return "Holy Healing";

        default:
            return "Unknown Skill";
    }
}