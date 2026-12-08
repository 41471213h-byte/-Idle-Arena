#ifndef CHARACTER_H
#define CHARACTER_H

#include "game.h"

// Create a character
Character createCharacter(CharacterClass type, Rarity rarity);

// Initialize starter characters
void initCharacters(Player *player);

// Assign a character to a team slot
int setTeamMember(Player *player, int slot, int index);

// Remove a character from the team
int removeTeamMember(Player *player, int slot);

// Check whether a character is in the team
int isInTeam(const Player *player, int index);

// Count team members
int getTeamCount(const Player *player);

// Calculate character combat power
int getCombatPower(Character character);

// Calculate total team combat power
int getTeamPower(const Player *player);

// Get skill description
const char *getSkillName(CharacterClass type);

#endif