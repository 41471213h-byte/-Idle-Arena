#include "save.h"
#include <stdio.h>
#include <string.h>

static const char *resolvePath(const char *filename) {
    return (filename != NULL && filename[0] != '\0') ? filename : SAVE_FILE_PATH;
}

static int isValidPlayerData(const Player *p) {
    if (p == NULL) return 0;
    if (p->level < 1 || p->stage < 1 || p->stage > MAX_STAGE) return 0;
    if (p->gold < 0 || p->exp < 0 || p->tickets < 0) return 0;
    if (p->characterCount < 0 || p->characterCount > MAX_CHARACTERS) return 0;

    for (int i = 0; i < TEAM_SIZE; i++) {
        int idx = p->team[i];
        if (idx < -1 || idx >= p->characterCount) {
            return 0;
        }
    }
    return 1;
}

int saveGame(const Player *player, const char *filename) {
    if (!isValidPlayerData(player)) {
        return 0;
    }

    FILE *fp = fopen(resolvePath(filename), "wb");
    if (fp == NULL) {
        return 0;
    }

    SaveData data;
    memset(&data, 0, sizeof(SaveData));
    data.magic = SAVE_MAGIC;
    data.version = SAVE_VERSION;
    data.player = *player;

    size_t written = fwrite(&data, sizeof(SaveData), 1, fp);
    fclose(fp);

    return (written == 1) ? 1 : 0;
}

int loadGame(Player *player, const char *filename) {
    if (player == NULL) {
        return 0;
    }

    FILE *fp = fopen(resolvePath(filename), "rb");
    if (fp == NULL) {
        return 0;
    }

    SaveData data;
    memset(&data, 0, sizeof(SaveData));
    size_t readCount = fread(&data, sizeof(SaveData), 1, fp);
    fclose(fp);

    if (readCount != 1) {
        return 0;
    }
    if (data.magic != SAVE_MAGIC || data.version != SAVE_VERSION) {
        return 0;
    }
    if (!isValidPlayerData(&data.player)) {
        return 0;
    }

    *player = data.player;
    return 1;
}

int hasSaveFile(const char *filename) {
    FILE *fp = fopen(resolvePath(filename), "rb");
    if (fp == NULL) {
        return 0;
    }
    fclose(fp);
    return 1;
}

int deleteSaveFile(const char *filename) {
    return (remove(resolvePath(filename)) == 0) ? 1 : 0;
}