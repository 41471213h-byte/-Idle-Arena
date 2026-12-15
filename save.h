#ifndef SAVE_H
#define SAVE_H

#include "game.h"

#define SAVE_FILE_PATH "idle_arena_save.dat"
#define SAVE_MAGIC 0x49444C45u
#define SAVE_VERSION 1

typedef struct {
    unsigned int magic;
    int version;
    Player player;
} SaveData;

int saveGame(const Player *player, const char *filename);
int loadGame(Player *player, const char *filename);
int hasSaveFile(const char *filename);
int deleteSaveFile(const char *filename);

#endif /* SAVE_H */