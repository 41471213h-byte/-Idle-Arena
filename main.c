#include "raylib.h"
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <string.h>

#include "game.h"
#include "character.h"
#include "progression.h"
#include "enemy.h"
#include "battle.h"
#include "achievement.h"
#include "save.h"
#include "synergy.h"
#include "visual.h"

#define SCREEN_WIDTH 1000
#define SCREEN_HEIGHT 700

// Game screens
typedef enum {
    MENU,
    BATTLE,
    CHARACTERS,
    SUMMON,
    UPGRADE,
    TEAM,
    TITLE,
    CONFIRM_NEW,
    ACHIEVEMENTS,
    ENEMY_PREVIEW
} GameScreen;

// Game colors
Color background = {16, 20, 31, 255};
Color buttonColor = {38, 50, 71, 255};
Color hoverColor = {65, 83, 110, 255};
Color goldColor = {239, 202, 128, 255};
Color enemyColor = {65, 35, 45, 255};

// ==============================
// UI FUNCTIONS
// ==============================

void centerText(const char *text, int y,
                int fontSize, Color color) {

    while (fontSize > 12 && MeasureText(text, fontSize) > SCREEN_WIDTH - 40) {
        fontSize--;
    }

    int width = MeasureText(text, fontSize);

    DrawText(
        text,
        (SCREEN_WIDTH - width) / 2,
        y,
        fontSize,
        color
    );
}

bool drawButton(Rectangle rect, const char *text) {

    bool hover = CheckCollisionPointRec(
        GetMousePosition(), rect
    );

    DrawRectangleRec(
        rect,
        hover ? hoverColor : buttonColor
    );

    DrawRectangleLinesEx(rect, 2, goldColor);

    int fontSize = 22;

    while (fontSize > 12 &&
           MeasureText(text, fontSize) > rect.width - 12) {
        fontSize--;
    }

    int width = MeasureText(text, fontSize);

    DrawText(
        text,
        (int)(rect.x + (rect.width - width) / 2),
        (int)(rect.y + (rect.height - fontSize) / 2),
        fontSize,
        goldColor
    );

    return hover &&
           IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// ==============================
// RARITY FUNCTIONS
// ==============================

Color getRarityColor(Rarity rarity) {

    switch (rarity) {
        case R:   return SKYBLUE;
        case SR:  return PURPLE;
        case SSR: return GOLD;
        default:  return WHITE;
    }
}

const char *getRarityName(Rarity rarity) {

    switch (rarity) {
        case R:   return "R";
        case SR:  return "SR";
        case SSR: return "SSR";
        default:  return "?";
    }
}

// ==============================
// PLAYER INFORMATION
// ==============================

void drawPlayerInfo(const Player *player) {

    DrawText(
        TextFormat("Lv. %d", player->level),
        25, 25, 22, WHITE
    );

    DrawText(
        TextFormat("Gold: %d", player->gold),
        210, 25, 22, goldColor
    );

    DrawText(
        TextFormat("Tickets: %d", player->tickets),
        460, 25, 22, WHITE
    );

    DrawText(
        TextFormat("Stage: %d", player->stage),
        780, 25, 22, WHITE
    );
}

// ==============================
// HEALTH BAR
// ==============================

void drawHPBar(Rectangle rect,
               int hp, int maxHp, Color color) {

    // Keep the original interface; visual.c chooses color from HP ratio.
    (void)color;
    drawHealthBar(rect, hp, maxHp);
}

// Keep long names and values inside the text area beside each portrait.
static void drawFittedText(const char *text, int x, int y,
                           int fontSize, int maxWidth, Color color) {
    while (fontSize > 10 && MeasureText(text, fontSize) > maxWidth) {
        fontSize--;
    }
    DrawText(text, x, y, fontSize, color);
}

// ==============================
// CHARACTER CARD
// ==============================

void drawCardUI(Character card, int x, int y) {

    Color rarityColor = getRarityColor(card.rarity);

    Rectangle rect = {x, y, 220, 320};

    DrawRectangleRec(rect, buttonColor);
    DrawRectangleLinesEx(rect, 3, rarityColor);

    DrawText(
        getRarityName(card.rarity),
        x + 15, y + 12, 28, rarityColor
    );

    DrawText(
        TextFormat("CP: %d", getCombatPower(card)),
        x + 100, y + 17, 18, goldColor
    );

    drawFittedText(card.name, x + 15, y + 50, 25, 190, WHITE);

    // Portrait occupies the upper right; all original stats remain visible.
    drawHeroPortrait(card.classType, (Rectangle){x + 132, y + 82, 76, 76});

    drawFittedText(
        TextFormat("Level: %d", card.level),
        x + 15, y + 85, 20, 111, WHITE
    );

    drawFittedText(
        TextFormat("HP: %d", card.maxHp),
        x + 15, y + 115, 20, 111, GREEN
    );

    drawFittedText(
        TextFormat("ATK: %d", card.attack),
        x + 15, y + 145, 20, 111, RED
    );

    DrawText(
        TextFormat("DEF: %d", card.defense),
        x + 15, y + 175, 20, SKYBLUE
    );

    DrawText(
        TextFormat("SPD: %d", card.speed),
        x + 15, y + 205, 20, YELLOW
    );

    DrawText(
        TextFormat("CRIT: %d%%", card.critRate),
        x + 15, y + 235, 18, WHITE
    );

    DrawText(
        TextFormat("DODGE: %d%%", card.dodgeRate),
        x + 15, y + 260, 18, WHITE
    );

    DrawText(
        getSkillName(card.classType),
        x + 15, y + 290, 18, goldColor
    );
}

// ==============================
// TEAM CARD
// ==============================

void drawTeamCard(Character card, int x, int y) {

    Color rarityColor = getRarityColor(card.rarity);

    DrawRectangle(x, y, 240, 145, buttonColor);

    DrawRectangleLinesEx(
        (Rectangle){x, y, 240, 145},
        2,
        rarityColor
    );

    drawHeroPortrait(card.classType, (Rectangle){x + 174, y + 7, 53, 53});

    drawFittedText(
        TextFormat("%s  %s",
                   getRarityName(card.rarity),
                   card.name),
        x + 12, y + 10, 22, 155, rarityColor
    );

    drawFittedText(
        TextFormat("Lv.%d  CP:%d",
                   card.level,
                   getCombatPower(card)),
        x + 12, y + 37, 18, 155, WHITE
    );

    drawHPBar(
        (Rectangle){x + 12, y + 63, 216, 12},
        card.hp,
        card.maxHp,
        GREEN
    );

    DrawText(
        TextFormat("HP: %d / %d",
                   card.hp, card.maxHp),
        x + 12, y + 81, 17, GREEN
    );

    DrawText(
        TextFormat("ATK:%d  DEF:%d",
                   card.attack, card.defense),
        x + 12, y + 102, 18, WHITE
    );

    DrawText(
        TextFormat("SPD:%d  CRIT:%d%%",
                   card.speed, card.critRate),
        x + 12, y + 123, 16, LIGHTGRAY
    );
}

// ==============================
// ENEMY FUNCTIONS
// ==============================

const char *getEnemyTypeName(EnemyType type) {

    switch (type) {
        case NORMAL:
            return "NORMAL ENEMY";

        case MINI_BOSS:
            return "MINI BOSS";

        case BIG_BOSS:
            return "BIG BOSS";

        default:
            return "UNKNOWN";
    }
}

Color getEnemyTypeColor(EnemyType type) {

    switch (type) {
        case NORMAL:
            return LIGHTGRAY;

        case MINI_BOSS:
            return ORANGE;

        case BIG_BOSS:
            return RED;

        default:
            return WHITE;
    }
}

int getTotalEnemyPower(const Enemy enemies[],
                       int enemyCount) {

    int total = 0;

    for (int i = 0; i < enemyCount; i++) {
        total += getEnemyPower(enemies[i]);
    }

    return total;
}

// ==============================
// ENEMY CARD UI
// ==============================

void drawEnemyCard(Enemy enemy, int x, int y) {

    Color borderColor = getEnemyTypeColor(enemy.type);

    DrawRectangle(x, y, 240, 190, enemyColor);

    DrawRectangleLinesEx(
        (Rectangle){x, y, 240, 190},
        3,
        borderColor
    );

    DrawText(
        getEnemyTypeName(enemy.type),
        x + 12, y + 10, 17, borderColor
    );

    drawEnemyPortrait(enemy.name, (Rectangle){x + 169, y + 27, 59, 59});

    drawFittedText(
        enemy.name,
        x + 12, y + 34, 24, 150, WHITE
    );

    drawFittedText(
        TextFormat("CP: %d", getEnemyPower(enemy)),
        x + 12, y + 64, 18, 150, goldColor
    );

    drawHPBar(
        (Rectangle){x + 12, y + 90, 216, 12},
        enemy.hp,
        enemy.maxHp,
        RED
    );

    DrawText(
        TextFormat("HP: %d / %d",
                   enemy.hp, enemy.maxHp),
        x + 12, y + 108, 18, WHITE
    );

    DrawText(
        TextFormat("ATK:%d  DEF:%d",
                   enemy.attack, enemy.defense),
        x + 12, y + 133, 18, WHITE
    );

    DrawText(
        TextFormat("SPD:%d  CRIT:%d%%",
                   enemy.speed, enemy.critRate),
        x + 12, y + 156, 16, LIGHTGRAY
    );

    DrawText(
        getEnemySkillName(enemy),
        x + 12, y + 174, 14, borderColor
    );
}

// ==============================
// SAVE, ACHIEVEMENTS AND BATTLE HELPERS
// ==============================

static void resetPlayer(Player *p,AchievementState *a){
    *p=(Player){.level=1,.gold=500,.tickets=3,.stage=1,.team={-1,-1,-1}};
    initCharacters(p); initAchievements(a);
    a->items[ACH_CONQUER_ALL_STAGES].description="Defeat Stage 20 Boss";
}
// Store only numeric achievement flags; never serialize string pointers.
#define META_MAGIC 0x41434835u
#define TEMP_SAVE "idle_arena_save.tmp"
#define BACKUP_SAVE "idle_arena_save.bak"
typedef struct { unsigned int magic, mask; } AchievementRecord;
static bool cleared(const AchievementState *a){
    return a->items[ACH_CONQUER_ALL_STAGES].unlocked != 0;
}
static void restoreMask(AchievementState *a,unsigned int mask){
    initAchievements(a);
    a->items[ACH_CONQUER_ALL_STAGES].description="Defeat Stage 20 Boss";
    for(int i=0;i<MAX_ACHIEVEMENTS;i++) if(mask & (1u<<i)){
        a->items[i].unlocked=1; a->unlockedCount++;
    }
}
static bool restoreGame(Player *p,AchievementState *a){
    Player loaded;
    const char *path = hasSaveFile(SAVE_FILE_PATH) ? SAVE_FILE_PATH : BACKUP_SAVE;
    if(!loadGame(&loaded,path)) return false;
    FILE *f=fopen(path,"rb");
    if(!f) return false;
    AchievementRecord record={0};
    bool ok=fseek(f,(long)sizeof(SaveData),SEEK_SET)==0 &&
        fread(&record,sizeof(record),1,f)==1 && record.magic==META_MAGIC &&
        (record.mask >> MAX_ACHIEVEMENTS)==0;
    fclose(f);
    if(!ok) return false; // Legacy save cannot reliably recover claimed rewards.
    for (int i = 0; i < TEAM_SIZE; i++) {
        for (int j = 0; j < i; j++) {
            if (loaded.team[i] >= 0 && loaded.team[i] == loaded.team[j]) {
                loaded.team[i] = -1;
            }
        }
    }
    *p=loaded; restoreMask(a,record.mask); return true;
}
static bool persist(Player *p,const AchievementState *a){
    AchievementRecord record={META_MAGIC,0};
    for(int i=0;i<MAX_ACHIEVEMENTS;i++) if(a->items[i].unlocked) record.mask|=1u<<i;
    // Original saveGame writes the original Player format; append metadata.
    if(!saveGame(p,TEMP_SAVE)) return false;
    FILE *f=fopen(TEMP_SAVE,"ab");
    if(!f){remove(TEMP_SAVE);return false;}
    bool ok=fwrite(&record,sizeof(record),1,f)==1;
    if(fclose(f)!=0) ok=false;
    if(!ok){remove(TEMP_SAVE);return false;}
    bool hadSave=hasSaveFile(SAVE_FILE_PATH)!=0;
    if(hadSave){
        remove(BACKUP_SAVE);
        if(rename(SAVE_FILE_PATH,BACKUP_SAVE)!=0){remove(TEMP_SAVE);return false;}
    }
    if(rename(TEMP_SAVE,SAVE_FILE_PATH)!=0){
        if(hadSave) rename(BACKUP_SAVE,SAVE_FILE_PATH);
        remove(TEMP_SAVE);return false;
    }
    return true;
}
static void changed(Player *p,AchievementState *a,const char *success,char *message,size_t n){
    // The original achievement module treats reaching stage 20 as completion.
    // Evaluate a temporary copy at stage 19 until the final boss actually dies.
    Player evaluation=*p;
    if(!cleared(a) && evaluation.stage>=MAX_STAGE) evaluation.stage=MAX_STAGE-1;
    int count=updateAchievements(a,&evaluation);
    p->gold=evaluation.gold; p->tickets=evaluation.tickets;
    bool ok=persist(p,a);
    if(count) snprintf(message,n,"%s | %d achievement(s) unlocked%s",success,count,ok?"":" | SAVE FAILED");
    else snprintf(message,n,"%s%s",success,ok?"":" | SAVE FAILED");
}
static void awardFinalAchievement(Player *p,AchievementState *a){
    Achievement *final=&a->items[ACH_CONQUER_ALL_STAGES];
    if(!final->unlocked){
        final->unlocked=1; a->unlockedCount++;
        p->gold+=final->rewardGold; p->tickets+=final->rewardTickets;
    }
}
static bool startFight(const Player *p,BattleState *b,SynergyState *s,int stage){
    Enemy enemies[TEAM_SIZE]={0};
    int count=generateEnemies(stage,enemies);
    if(count<=0 || getTeamCount(p)<=0) return false;
    // Apply bonuses before initBattle builds the speed-sorted turn queue.
    Player copy=*p;
    Character heroes[TEAM_SIZE]; int indices[TEAM_SIZE],n=0;
    for(int i=0;i<TEAM_SIZE;i++){
        int k=p->team[i]; if(k>=0 && k<p->characterCount){indices[n]=k; heroes[n++]=p->collection[k];}
    }
    evaluateHeroesSynergies(heroes,n,s);
    applySynergiesToHeroes(heroes,n,s);
    for(int i=0;i<n;i++) copy.collection[indices[i]]=heroes[i];
    initBattle(b,&copy,enemies,count);
    // Expire any old floating text before a new battle starts.
    for (int i = 0; i < 12; i++) {
        updateVisualEffects(0.1f);
    }
    return getBattleResult(b)==BATTLE_RUNNING;
}

// ==============================
// BATTLE VISUAL EFFECTS
// ==============================

static void updateBattleWithVisuals(BattleState *battle, float deltaTime) {
    int oldHeroHp[TEAM_SIZE] = {0};
    int oldEnemyHp[TEAM_SIZE] = {0};
    int previousAction = battle->actionSerial;

    for (int i = 0; i < battle->heroCount; i++) {
        oldHeroHp[i] = battle->heroes[i].hp;
    }
    for (int i = 0; i < battle->enemyCount; i++) {
        oldEnemyHp[i] = battle->enemies[i].hp;
    }

    updateBattle(battle, deltaTime);

    // Compare actual HP changes so group attacks and healing are shown too.
    bool damageDealt = false;
    int heroStart = (SCREEN_WIDTH - (battle->heroCount * 240
                     + (battle->heroCount - 1) * 30)) / 2;
    int enemyStart = (SCREEN_WIDTH - (battle->enemyCount * 240
                      + (battle->enemyCount - 1) * 30)) / 2;

    for (int i = 0; i < battle->heroCount; i++) {
        int difference = oldHeroHp[i] - battle->heroes[i].hp;
        if (difference != 0) {
            spawnDamageText(
                (Vector2){heroStart + i * 270 + 120, 455},
                difference, difference > 0 ? RED : GREEN
            );
            if (difference > 0) damageDealt = true;
        }
    }

    for (int i = 0; i < battle->enemyCount; i++) {
        int difference = oldEnemyHp[i] - battle->enemies[i].hp;
        if (difference != 0) {
            spawnDamageText(
                (Vector2){enemyStart + i * 270 + 120, 225},
                difference, difference > 0 ? RED : GREEN
            );
            if (difference > 0) damageDealt = true;
        }
    }

    if (damageDealt || (battle->actionSerial != previousAction &&
                        battle->lastDamage > 0)) {
        playGameSound(VISUAL_SOUND_ATTACK);
    }
}

// ==============================
// MAIN FUNCTION
// ==============================

int main(void) {

    srand((unsigned int)time(NULL));

    InitWindow(
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        "Idle Arena v0.6"
    );

    SetTargetFPS(60);
    ChangeDirectory(GetApplicationDirectory());

    // Load textures and audio after the window and working directory exist.
    loadVisualAssets();

    Player player = {
        .level = 1,
        .exp = 0,
        .gold = 500,
        .tickets = 3,
        .stage = 1,
        .characterCount = 0,
        .team = {-1, -1, -1}
    };

    AchievementState achievements;
    resetPlayer(&player, &achievements);
    BattleState battle = {0};
    SynergyState synergy = {0};
    int fightStage = 1;
    bool activeGame = false;
    bool settled = false;
    char summary[256] = "";

    // Enemy data
    Enemy enemies[TEAM_SIZE] = {0};

    int enemyCount = 0;

    // Preview stage does not change real progress
    int previewStage = player.stage;

    GameScreen screen = TITLE;

    bool running = true;

    int lastDraw = -1;
    int selected = 0;
    int selectedSlot = 0;
    int teamSelected = 0;

    char message[256] = "";

    while (!WindowShouldClose() && running) {

        float deltaTime = GetFrameTime();
        updateVisualEffects(deltaTime);

        if (screen == BATTLE && getBattleResult(&battle) == BATTLE_RUNNING) {
            updateBattleWithVisuals(&battle, deltaTime);
        }

        // Settle each completed battle exactly once.
        if (screen == BATTLE && !settled) {
            BattleResult result = getBattleResult(&battle);

            if (result == BATTLE_WIN) {
                settled = true;
                playGameSound(VISUAL_SOUND_VICTORY);
                giveReward(&player, getStageType(fightStage));

                if (fightStage == player.stage) {
                    if (player.stage < MAX_STAGE) {
                        player.stage++;
                    } else {
                        awardFinalAchievement(&player, &achievements);
                    }
                }

                changed(&player, &achievements,
                        fightStage == MAX_STAGE ? "Arena cleared!" : "Victory! Rewards granted.",
                        message, sizeof(message));
            } else if (result == BATTLE_LOSE) {
                settled = true;
                playGameSound(VISUAL_SOUND_DEFEAT);
                snprintf(message, sizeof(message), "Defeat. Upgrade your heroes and retry.");
            }
        }

        BeginDrawing();

        ClearBackground(background);

        // Select the visual background for the current screen.
        int backgroundType = VISUAL_BG_MENU;
        if (screen == BATTLE || screen == ENEMY_PREVIEW) {
            backgroundType = VISUAL_BG_BATTLE;
        } else if (screen == SUMMON) {
            backgroundType = VISUAL_BG_SUMMON;
        }
        drawGameBackground(backgroundType);

        // Keep text readable over both actual images and fallback backgrounds.
        DrawRectangle(0, 0, SCREEN_WIDTH, 62, (Color){16, 20, 31, 225});

        if (screen != TITLE && screen != CONFIRM_NEW) {
            drawPlayerInfo(&player);
        }

        switch (screen) {

            // =========================
            // MAIN MENU
            // =========================

            case TITLE:

                centerText("IDLE ARENA", 100, 60, goldColor);
                centerText("Fantasy Card Battle RPG", 175, 24, LIGHTGRAY);

                if (drawButton((Rectangle){350, 260, 300, 55}, "NEW GAME")) {
                    if (hasSaveFile(SAVE_FILE_PATH) || hasSaveFile(BACKUP_SAVE)) {
                        screen = CONFIRM_NEW;
                    } else {
                        resetPlayer(&player, &achievements);
                        activeGame = true;
                        changed(&player, &achievements, "New game started", message, sizeof(message));
                        screen = MENU;
                    }
                }

                if (drawButton((Rectangle){350, 335, 300, 55}, "CONTINUE")) {
                    if (restoreGame(&player, &achievements)) {
                        activeGame = true;
                        selected = 0;
                        teamSelected = 0;
                        selectedSlot = 0;
                        lastDraw = -1;
                        snprintf(message, sizeof(message), "Game loaded!");
                        screen = MENU;
                    } else {
                        snprintf(message, sizeof(message), "No compatible save. Start a new game.");
                    }
                }

                if (drawButton((Rectangle){350, 410, 300, 55}, "EXIT GAME")) {
                    running = false;
                }

                centerText(message, 510, 20, LIGHTGRAY);
                centerText("Version 0.6", 650, 18, GRAY);
                break;

            case CONFIRM_NEW:

                centerText("Start a new game?", 180, 40, goldColor);
                centerText("This replaces your previous save.", 240, 22, WHITE);

                if (drawButton((Rectangle){350, 320, 300, 55}, "YES - NEW GAME")) {
                    resetPlayer(&player, &achievements);
                    activeGame = true;
                    selected = 0;
                    teamSelected = 0;
                    selectedSlot = 0;
                    lastDraw = -1;
                    changed(&player, &achievements, "New game started", message, sizeof(message));
                    screen = MENU;
                }

                if (drawButton((Rectangle){350, 395, 300, 55}, "CANCEL")) {
                    screen = TITLE;
                    message[0] = '\0';
                }
                break;

            case MENU:

                centerText(
                    "IDLE ARENA",
                    80, 60, goldColor
                );

                centerText(
                    "Fantasy Card Battle RPG",
                    155, 24, LIGHTGRAY
                );

                if (drawButton(
                    (Rectangle){350, 205, 300, 55},
                    "START BATTLE")) {

                    message[0] = '\0';

                    fightStage = player.stage;

                    if (startFight(&player, &battle, &synergy, fightStage)) {
                        settled = false;
                        screen = BATTLE;
                    } else {
                        snprintf(message, sizeof(message), "Select a valid team first!");
                    }
                }

                if (drawButton(
                    (Rectangle){350, 270, 300, 55},
                    "CHARACTERS")) {

                    selected = 0;
                    message[0] = '\0';
                    screen = CHARACTERS;
                }

                if (drawButton(
                    (Rectangle){350, 335, 300, 55},
                    "TEAM FORMATION")) {

                    selectedSlot = 0;
                    teamSelected = 0;
                    message[0] = '\0';
                    screen = TEAM;
                }

                if (drawButton(
                    (Rectangle){350, 400, 300, 55},
                    "SUMMON")) {

                    message[0] = '\0';
                    screen = SUMMON;
                }

                if (drawButton(
                    (Rectangle){350, 465, 300, 55},
                    "UPGRADE")) {

                    selected = 0;
                    message[0] = '\0';
                    screen = UPGRADE;
                }

                if (drawButton(
                    (Rectangle){350, 530, 300, 55},
                    "EXIT GAME")) {

                    if (persist(&player, &achievements)) {
                        running = false;
                    } else {
                        snprintf(message, sizeof(message), "Save failed!");
                    }
                }

                // Additional functions beside the original main menu.
                if (drawButton((Rectangle){690, 270, 260, 55}, "ACHIEVEMENTS")) {
                    screen = ACHIEVEMENTS;
                    message[0] = '\0';
                }
                if (drawButton((Rectangle){690, 335, 260, 55}, "SAVE GAME")) {
                    snprintf(message, sizeof(message), "%s",
                             persist(&player, &achievements) ? "Game saved!" : "Save failed!");
                }
                if (drawButton((Rectangle){690, 400, 260, 55}, "ENEMY PREVIEW")) {
                    previewStage = player.stage;
                    enemyCount = generateEnemies(previewStage, enemies);
                    if (enemyCount > 0) {
                        screen = ENEMY_PREVIEW;
                    } else {
                        snprintf(message, sizeof(message), "Enemy generation failed!");
                    }
                }

                centerText(
                    message,
                    605, 20, LIGHTGRAY
                );

                centerText(
                    "Version 0.6",
                    650, 18, GRAY
                );

                break;

            // =========================
            // SUMMON SYSTEM
            // =========================

            case SUMMON:

                centerText(
                    "HERO SUMMON",
                    75, 40, goldColor
                );

                if (lastDraw >= 0) {

                    drawCardUI(
                        player.collection[lastDraw],
                        390, 130
                    );
                    drawSummonEffect((Rectangle){390, 130, 220, 320});

                } else {

                    DrawRectangle(
                        390, 130, 220, 320,
                        buttonColor
                    );

                    DrawRectangleLinesEx(
                        (Rectangle){390, 130, 220, 320},
                        3, goldColor
                    );

                    centerText(
                        "?", 220, 100, goldColor
                    );
                }

                centerText(
                    "R:70%   SR:25%   SSR:5%",
                    465, 22, LIGHTGRAY
                );

                centerText(
                    message, 495, 20, WHITE
                );

                if (drawButton(
                    (Rectangle){300, 530, 400, 55},
                    player.tickets > 0
                    ? "SUMMON - 1 Ticket"
                    : "SUMMON - 200 Gold")) {

                    int result = drawCard(&player);

                    if (result >= 0) {

                        lastDraw = result;
                        startSummonEffect(player.collection[result].rarity);
                        playGameSound(VISUAL_SOUND_SUMMON);
                        changed(&player, &achievements, "Summon successful!", message, sizeof(message));

                    } else if (result == -1) {

                        snprintf(message, sizeof(message), "%s", "Collection is full!");

                    } else {

                        snprintf(message, sizeof(message), "%s", "Not enough resources!");
                    }
                }

                if (drawButton(
                    (Rectangle){350, 615, 300, 55},
                    "BACK TO MENU")) {

                    message[0] = '\0';
                    screen = MENU;
                }

                break;

            // =========================
            // CHARACTER COLLECTION
            // =========================

            case CHARACTERS:

                centerText(
                    "CHARACTER COLLECTION",
                    75, 36, goldColor
                );

                if (player.characterCount == 0) {

                    centerText(
                        "No characters yet.",
                        300, 30, LIGHTGRAY
                    );

                } else {

                    drawCardUI(
                        player.collection[selected],
                        390, 135
                    );

                    centerText(
                        TextFormat("%d / %d",
                                   selected + 1,
                                   player.characterCount),
                        470, 24, WHITE
                    );

                    if (isInTeam(&player, selected)) {

                        centerText(
                            "IN TEAM",
                            500, 20, GREEN
                        );
                    }

                    if (drawButton(
                        (Rectangle){200, 270, 140, 55},
                        "PREV")) {

                        if (selected > 0)
                            selected--;
                    }

                    if (drawButton(
                        (Rectangle){660, 270, 140, 55},
                        "NEXT")) {

                        if (selected <
                            player.characterCount - 1)
                            selected++;
                    }

                    if (drawButton(
                        (Rectangle){350, 540, 300, 55},
                        "UPGRADE")) {

                        message[0] = '\0';
                        screen = UPGRADE;
                    }
                }

                if (drawButton(
                    (Rectangle){350, 615, 300, 55},
                    "BACK TO MENU")) {

                    message[0] = '\0';
                    screen = MENU;
                }

                break;

            // =========================
            // UPGRADE SYSTEM
            // =========================

            case UPGRADE:

                centerText(
                    "HERO UPGRADE",
                    75, 40, goldColor
                );

                if (player.characterCount == 0) {

                    centerText(
                        "No characters available.",
                        300, 28, LIGHTGRAY
                    );

                } else {

                    drawCardUI(
                        player.collection[selected],
                        390, 130
                    );

                    if (drawButton(
                        (Rectangle){200, 260, 140, 55},
                        "PREV")) {

                        if (selected > 0)
                            selected--;

                        message[0] = '\0';
                    }

                    if (drawButton(
                        (Rectangle){660, 260, 140, 55},
                        "NEXT")) {

                        if (selected <
                            player.characterCount - 1)
                            selected++;

                        message[0] = '\0';
                    }

                    int cost = getUpgradeCost(
                        player.collection[selected]
                    );

                    centerText(
                        "HP +20  ATK +5  DEF +2  SPD +1",
                        465, 20, GREEN
                    );

                    centerText(
                        message,
                        495, 20, WHITE
                    );

                    if (drawButton(
                        (Rectangle){300, 530, 400, 55},
                        TextFormat(
                            "UPGRADE - %d Gold", cost
                        ))) {

                        int result = upgradeCharacter(
                            &player,
                            selected
                        );

                        if (result == 1) {

                            changed(&player, &achievements, "Upgrade successful!", message, sizeof(message));

                        } else if (result == -2) {

                            snprintf(message, sizeof(message), "%s", "Maximum level reached!");

                        } else if (result == -3) {

                            snprintf(message, sizeof(message), "%s", "Not enough gold!");

                        } else {

                            snprintf(message, sizeof(message), "%s", "Invalid character!");
                        }
                    }
                }

                if (drawButton(
                    (Rectangle){350, 615, 300, 55},
                    "BACK TO MENU")) {

                    message[0] = '\0';
                    screen = MENU;
                }

                break;

            // =========================
            // TEAM FORMATION
            // =========================

            case TEAM:

                centerText(
                    "TEAM FORMATION",
                    70, 36, goldColor
                );

                centerText(
                    TextFormat(
                        "Members: %d / %d    Team Power: %d",
                        getTeamCount(&player),
                        TEAM_SIZE,
                        getTeamPower(&player)
                    ),
                    115, 22, WHITE
                );

                for (int i = 0; i < TEAM_SIZE; i++) {

                    int x = 110 + i * 270;

                    Rectangle slot = {
                        x, 165, 240, 145
                    };

                    int index = player.team[i];

                    if (index >= 0 &&
                        index < player.characterCount) {

                        drawTeamCard(
                            player.collection[index],
                            x, 165
                        );

                    } else {

                        DrawRectangleRec(
                            slot, buttonColor
                        );

                        DrawText(
                            "EMPTY SLOT",
                            x + 50, 220,
                            22, LIGHTGRAY
                        );
                    }

                    DrawText(
                        TextFormat("SLOT %d", i + 1),
                        x, 145, 18, WHITE
                    );

                    if (i == selectedSlot) {

                        DrawRectangleLinesEx(
                            slot, 4, goldColor
                        );
                    }

                    if (CheckCollisionPointRec(
                            GetMousePosition(), slot
                        ) &&
                        IsMouseButtonPressed(
                            MOUSE_BUTTON_LEFT
                        )) {

                        selectedSlot = i;
                        message[0] = '\0';
                    }
                }

                if (drawButton(
                    (Rectangle){350, 320, 300, 40},
                    "REMOVE MEMBER")) {

                    removeTeamMember(
                        &player,
                        selectedSlot
                    );

                    changed(&player, &achievements, "Member removed!", message, sizeof(message));
                }

                centerText(
                    TextFormat(
                        "Select hero for Slot %d",
                        selectedSlot + 1
                    ),
                    370, 22, goldColor
                );

                if (player.characterCount > 0) {

                    drawTeamCard(
                        player.collection[teamSelected],
                        380, 400
                    );

                    if (drawButton(
                        (Rectangle){200, 445, 130, 50},
                        "PREV")) {

                        if (teamSelected > 0)
                            teamSelected--;

                        message[0] = '\0';
                    }

                    if (drawButton(
                        (Rectangle){670, 445, 130, 50},
                        "NEXT")) {

                        if (teamSelected <
                            player.characterCount - 1)
                            teamSelected++;

                        message[0] = '\0';
                    }

                    if (drawButton(
                        (Rectangle){350, 555, 300, 40},
                        "ASSIGN TO TEAM")) {

                        int result = setTeamMember(
                            &player,
                            selectedSlot,
                            teamSelected
                        );

                        if (result == 1) {

                            changed(&player, &achievements, "Team updated!", message, sizeof(message));

                        } else if (result == -3) {

                            snprintf(message, sizeof(message), "%s", "Hero already in team!");

                        } else {

                            snprintf(message, sizeof(message), "%s", "Invalid selection!");
                        }
                    }
                }

                evaluateTeamSynergies(&player, &synergy);
                formatSynergySummary(&synergy, summary, sizeof(summary));
                DrawText("Active Synergies", 30, 380, 17, GREEN);
                int synergyY = 405;
                for (int i = 0; i < MAX_SYNERGIES; i++) {
                    if (synergy.list[i].active) {
                        DrawText(synergy.list[i].name, 30, synergyY, 15, GREEN);
                        synergyY += 20;
                    }
                }
                if (synergy.activeCount == 0) {
                    DrawText("None", 30, 405, 15, LIGHTGRAY);
                }

                centerText(
                    message,
                    600, 18, LIGHTGRAY
                );

                if (drawButton(
                    (Rectangle){350, 625, 300, 50},
                    "BACK TO MENU")) {

                    message[0] = '\0';
                    screen = MENU;
                }

                break;

            // =========================
            // BATTLE ARENA
            // =========================

            case ACHIEVEMENTS: {

                centerText("ACHIEVEMENTS", 65, 36, goldColor);
                centerText(TextFormat("Unlocked: %d / %d",
                                      getUnlockedAchievementCount(&achievements),
                                      MAX_ACHIEVEMENTS), 110, 22, WHITE);

                for (int i = 0; i < MAX_ACHIEVEMENTS; i++) {
                    const Achievement *ach = &achievements.items[i];
                    int x = 35 + (i % 2) * 475;
                    int y = 145 + (i / 2) * 110;

                    DrawRectangle(x, y, 455, 96, buttonColor);
                    DrawRectangleLinesEx((Rectangle){x, y, 455, 96}, 2,
                                         ach->unlocked ? GREEN : GRAY);
                    DrawText(ach->title, x + 12, y + 10, 22,
                             ach->unlocked ? GREEN : WHITE);
                    DrawText(ach->unlocked ? "UNLOCKED" : "LOCKED",
                             x + 330, y + 12, 15, ach->unlocked ? GREEN : GRAY);
                    DrawText(ach->description, x + 12, y + 40, 18, LIGHTGRAY);
                    DrawText(TextFormat("Reward: %d Gold + %d Tickets",
                                        ach->rewardGold, ach->rewardTickets),
                             x + 12, y + 68, 16, goldColor);
                }

                if (drawButton((Rectangle){350, 615, 300, 55}, "BACK TO MENU")) {
                    screen = MENU;
                    message[0] = '\0';
                }
                break;
            }

            // =========================
            // ACTUAL AUTO BATTLE
            // =========================

            case BATTLE: {

                BattleResult result = getBattleResult(&battle);
                EnemyType stageType = getStageType(fightStage);

                centerText("BATTLE ARENA", 65, 36, goldColor);
                centerText(TextFormat("Stage %d / %d    Round %d",
                                      fightStage, MAX_STAGE, battle.round),
                           110, 25, WHITE);
                centerText(getEnemyTypeName(stageType), 142, 20,
                           getEnemyTypeColor(stageType));

                // Draw live enemy copies instead of the generation buffer.
                int totalWidth = battle.enemyCount * 240 + (battle.enemyCount - 1) * 30;
                int startX = (SCREEN_WIDTH - totalWidth) / 2;

                for (int i = 0; i < battle.enemyCount; i++) {
                    int x = startX + i * 270;
                    drawEnemyCard(battle.enemies[i], x, 175);

                    if (battle.enemies[i].hp <= 0) {
                        DrawText("DEFEATED", x + 164, 185, 12, RED);
                    } else if (battle.enemyEnraged[i]) {
                        DrawText("ENRAGED", x + 170, 185, 12, ORANGE);
                    }

                    if (result == BATTLE_RUNNING && battle.attackerSide == 1 &&
                        battle.attackerIndex == i) {
                        DrawRectangleLinesEx((Rectangle){x, 175, 240, 190}, 4, goldColor);
                    }
                }

                centerText(TextFormat("Enemy Power: %d",
                                      getTotalEnemyPower(battle.enemies, battle.enemyCount)),
                           369, 18, RED);

                const char *status = result == BATTLE_WIN ? "VICTORY" :
                                     result == BATTLE_LOSE ? "DEFEAT" : "VS";
                centerText(status, 391, 25,
                           result == BATTLE_WIN ? GREEN : result == BATTLE_LOSE ? RED : goldColor);

                // Display live battle copies with synergy bonuses and current HP.
                int teamPower = 0;
                totalWidth = battle.heroCount * 240 + (battle.heroCount - 1) * 30;
                startX = (SCREEN_WIDTH - totalWidth) / 2;

                for (int i = 0; i < battle.heroCount; i++) {
                    int x = startX + i * 270;
                    drawTeamCard(battle.heroes[i], x, 422);
                    teamPower += getCombatPower(battle.heroes[i]);

                    if (battle.heroes[i].hp <= 0) {
                        DrawText("DEFEATED", x + 165, 503, 12, RED);
                    } else if (battle.heroShield[i]) {
                        DrawText("SHIELD", x + 170, 503, 12, SKYBLUE);
                    }

                    if (result == BATTLE_RUNNING && battle.attackerSide == 0 &&
                        battle.attackerIndex == i) {
                        DrawRectangleLinesEx((Rectangle){x, 422, 240, 145}, 4, goldColor);
                    }
                }

                centerText(TextFormat("Team Power: %d", teamPower), 571, 18, goldColor);
                formatSynergySummary(&synergy, summary, sizeof(summary));
                centerText(summary, 591, 16, GREEN);
                centerText(battle.log, 609, 17, WHITE);

                // Draw floating damage and healing above the live cards.
                drawVisualEffects();

                if (result == BATTLE_RUNNING) {
                    if (drawButton((Rectangle){350, 642, 300, 40}, "RETREAT TO MENU")) {
                        screen = MENU;
                        message[0] = '\0';
                    }
                } else {
                    // Show result message in the top status area on the next frame.
                    centerText(message, 46, 15, LIGHTGRAY);
                    if (drawButton((Rectangle){170, 642, 300, 40},
                                   result == BATTLE_WIN && fightStage < MAX_STAGE ?
                                   "NEXT STAGE" : "RETRY STAGE")) {
                        if (result == BATTLE_WIN) {
                            fightStage = player.stage;
                        }
                        if (startFight(&player, &battle, &synergy, fightStage)) {
                            settled = false;
                            message[0] = '\0';
                        } else {
                            screen = MENU;
                            snprintf(message, sizeof(message), "Battle initialization failed!");
                        }
                    }
                    if (drawButton((Rectangle){530, 642, 300, 40}, "BACK TO MENU")) {
                        screen = MENU;
                        message[0] = '\0';
                    }
                }
                break;
            }

            // =========================
            // ORIGINAL ENEMY PREVIEW (NO PROGRESSION OR REWARDS)
            // =========================

            case ENEMY_PREVIEW: {

                EnemyType stageType =
                    getStageType(previewStage);

                centerText(
                    "ENEMY PREVIEW - NO REWARDS",
                    65, 36, goldColor
                );

                centerText(
                    TextFormat(
                        "Preview Stage %d / %d",
                        previewStage,
                        MAX_STAGE
                    ),
                    110, 25, WHITE
                );

                centerText(
                    getEnemyTypeName(stageType),
                    142, 22,
                    getEnemyTypeColor(stageType)
                );

                // Center enemy cards
                int cardWidth = 240;
                int gap = 30;

                int totalWidth =
                    enemyCount * cardWidth
                    + (enemyCount - 1) * gap;

                int startX =
                    (SCREEN_WIDTH - totalWidth) / 2;

                for (int i = 0;
                     i < enemyCount;
                     i++) {

                    int x = startX +
                            i * (cardWidth + gap);

                    drawEnemyCard(
                        enemies[i],
                        x, 175
                    );
                }

                centerText(
                    TextFormat(
                        "Enemy Power: %d",
                        getTotalEnemyPower(
                            enemies,
                            enemyCount
                        )
                    ),
                    375, 20, RED
                );

                centerText(
                    "VS",
                    402, 26, goldColor
                );

                // Player team cards
                for (int i = 0;
                     i < TEAM_SIZE;
                     i++) {

                    int x = 110 + i * 270;

                    int index = player.team[i];

                    if (index >= 0 &&
                        index < player.characterCount) {

                        drawTeamCard(
                            player.collection[index],
                            x, 438
                        );

                    } else {

                        DrawRectangle(
                            x, 438, 240, 145,
                            buttonColor
                        );

                        DrawText(
                            "EMPTY SLOT",
                            x + 45, 495,
                            22, LIGHTGRAY
                        );
                    }
                }

                centerText(
                    TextFormat(
                        "Team Power: %d",
                        getTeamPower(&player)
                    ),
                    590, 20, goldColor
                );

                // Previous stage preview
                if (drawButton(
                    (Rectangle){25, 635, 170, 45},
                    "PREV STAGE")) {

                    if (previewStage > 1) {

                        previewStage--;

                        enemyCount = generateEnemies(
                            previewStage,
                            enemies
                        );
                    }
                }

                // Generate new enemies
                if (drawButton(
                    (Rectangle){210, 635, 180, 45},
                    "REGENERATE")) {

                    enemyCount = generateEnemies(
                        previewStage,
                        enemies
                    );
                }

                // Return to main menu
                if (drawButton(
                    (Rectangle){405, 635, 190, 45},
                    "BACK TO MENU")) {

                    message[0] = '\0';
                    screen = MENU;
                }

                // Return to actual stage
                if (drawButton(
                    (Rectangle){610, 635, 170, 45},
                    "RESET STAGE")) {

                    previewStage = player.stage;

                    enemyCount = generateEnemies(
                        previewStage,
                        enemies
                    );
                }

                // Next stage preview
                if (drawButton(
                    (Rectangle){795, 635, 180, 45},
                    "NEXT STAGE")) {

                    if (previewStage < MAX_STAGE) {

                        previewStage++;

                        enemyCount = generateEnemies(
                            previewStage,
                            enemies
                        );
                    }
                }

                break;
            }
        }

        EndDrawing();
    }

    if (activeGame && !persist(&player, &achievements)) {
        fprintf(stderr, "Could not save game.\n");
    }

    // Release textures and audio before closing the graphics context.
    unloadVisualAssets();
    CloseWindow();

    return 0;
}
