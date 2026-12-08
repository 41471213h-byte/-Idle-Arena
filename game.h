#ifndef GAME_H
#define GAME_H

#define MAX_STAGE 20
#define TEAM_SIZE 3
#define MAX_CHARACTERS 50

// Character classes
typedef enum {
    WARRIOR,
    MAGE,
    ASSASSIN,
    GUARDIAN,
    ARCHER,
    PRIEST
} CharacterClass;

// Card rarity
typedef enum {
    R,
    SR,
    SSR
} Rarity;

// Character data
typedef struct {
    char name[40];

    CharacterClass classType;
    Rarity rarity;

    int level;
    int hp;
    int maxHp;
    int attack;
    int defense;
    int speed;
    int critRate;
    int dodgeRate;
} Character;

// Enemy types
typedef enum {
    NORMAL,
    MINI_BOSS,
    BIG_BOSS
} EnemyType;

// Enemy data
typedef struct {
    char name[40];

    EnemyType type;

    int hp;
    int maxHp;
    int attack;
    int defense;
    int speed;
    int critRate;
    int dodgeRate;
} Enemy;

// Player data
typedef struct {
    int level;
    int exp;
    int gold;
    int tickets;
    int stage;

    Character collection[MAX_CHARACTERS];

    int characterCount;
    int team[TEAM_SIZE];
} Player;

#endif