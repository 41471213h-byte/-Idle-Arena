#include "raylib.h"
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>

#include "game.h"
#include "character.h"
#include "progression.h"
#include "enemy.h"

#define SCREEN_WIDTH 1000
#define SCREEN_HEIGHT 700

// Game screens
typedef enum {
    MENU,
    BATTLE,
    CHARACTERS,
    SUMMON,
    UPGRADE,
    TEAM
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

    float ratio = 0.0f;

    if (maxHp > 0) {
        ratio = (float)hp / maxHp;
    }

    if (ratio < 0.0f)
        ratio = 0.0f;

    if (ratio > 1.0f)
        ratio = 1.0f;

    DrawRectangleRec(rect, DARKGRAY);

    Rectangle fill = {
        rect.x,
        rect.y,
        rect.width * ratio,
        rect.height
    };

    DrawRectangleRec(fill, color);
    DrawRectangleLinesEx(rect, 1, WHITE);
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

    DrawText(card.name,
             x + 15, y + 50, 25, WHITE);

    DrawText(
        TextFormat("Level: %d", card.level),
        x + 15, y + 85, 20, WHITE
    );

    DrawText(
        TextFormat("HP: %d", card.maxHp),
        x + 15, y + 115, 20, GREEN
    );

    DrawText(
        TextFormat("ATK: %d", card.attack),
        x + 15, y + 145, 20, RED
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

    DrawText(
        TextFormat("%s  %s",
                   getRarityName(card.rarity),
                   card.name),
        x + 12, y + 10, 22, rarityColor
    );

    DrawText(
        TextFormat("Lv.%d  CP:%d",
                   card.level,
                   getCombatPower(card)),
        x + 12, y + 37, 18, WHITE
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

    DrawText(
        enemy.name,
        x + 12, y + 34, 24, WHITE
    );

    DrawText(
        TextFormat("CP: %d", getEnemyPower(enemy)),
        x + 12, y + 64, 18, goldColor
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
// MAIN FUNCTION
// ==============================

int main(void) {

    srand((unsigned int)time(NULL));

    InitWindow(
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        "Idle Arena v0.4"
    );

    SetTargetFPS(60);

    Player player = {
        .level = 1,
        .exp = 0,
        .gold = 500,
        .tickets = 3,
        .stage = 1,
        .characterCount = 0,
        .team = {-1, -1, -1}
    };

    initCharacters(&player);

    // Enemy data
    Enemy enemies[TEAM_SIZE] = {0};

    int enemyCount = 0;

    // Preview stage does not change real progress
    int previewStage = player.stage;

    GameScreen screen = MENU;

    bool running = true;

    int lastDraw = -1;
    int selected = 0;
    int selectedSlot = 0;
    int teamSelected = 0;

    const char *message = "";

    while (!WindowShouldClose() && running) {

        BeginDrawing();

        ClearBackground(background);

        drawPlayerInfo(&player);

        switch (screen) {

            // =========================
            // MAIN MENU
            // =========================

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

                    message = "";

                    if (getTeamCount(&player) > 0) {

                        previewStage = player.stage;

                        enemyCount = generateEnemies(
                            previewStage,
                            enemies
                        );

                        if (enemyCount > 0) {
                            screen = BATTLE;
                        } else {
                            message = "Enemy generation failed!";
                        }

                    } else {
                        message = "Select a team first!";
                    }
                }

                if (drawButton(
                    (Rectangle){350, 270, 300, 55},
                    "CHARACTERS")) {

                    selected = 0;
                    message = "";
                    screen = CHARACTERS;
                }

                if (drawButton(
                    (Rectangle){350, 335, 300, 55},
                    "TEAM FORMATION")) {

                    selectedSlot = 0;
                    teamSelected = 0;
                    message = "";
                    screen = TEAM;
                }

                if (drawButton(
                    (Rectangle){350, 400, 300, 55},
                    "SUMMON")) {

                    message = "";
                    screen = SUMMON;
                }

                if (drawButton(
                    (Rectangle){350, 465, 300, 55},
                    "UPGRADE")) {

                    selected = 0;
                    message = "";
                    screen = UPGRADE;
                }

                if (drawButton(
                    (Rectangle){350, 530, 300, 55},
                    "EXIT GAME")) {

                    running = false;
                }

                centerText(
                    message,
                    605, 20, LIGHTGRAY
                );

                centerText(
                    "Version 0.4",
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
                        message = "Summon successful!";

                    } else if (result == -1) {

                        message = "Collection is full!";

                    } else {

                        message = "Not enough resources!";
                    }
                }

                if (drawButton(
                    (Rectangle){350, 615, 300, 55},
                    "BACK TO MENU")) {

                    message = "";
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

                        message = "";
                        screen = UPGRADE;
                    }
                }

                if (drawButton(
                    (Rectangle){350, 615, 300, 55},
                    "BACK TO MENU")) {

                    message = "";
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

                        message = "";
                    }

                    if (drawButton(
                        (Rectangle){660, 260, 140, 55},
                        "NEXT")) {

                        if (selected <
                            player.characterCount - 1)
                            selected++;

                        message = "";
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

                            message = "Upgrade successful!";

                        } else if (result == -2) {

                            message = "Maximum level reached!";

                        } else if (result == -3) {

                            message = "Not enough gold!";

                        } else {

                            message = "Invalid character!";
                        }
                    }
                }

                if (drawButton(
                    (Rectangle){350, 615, 300, 55},
                    "BACK TO MENU")) {

                    message = "";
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
                        message = "";
                    }
                }

                if (drawButton(
                    (Rectangle){350, 320, 300, 40},
                    "REMOVE MEMBER")) {

                    removeTeamMember(
                        &player,
                        selectedSlot
                    );

                    message = "Member removed!";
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

                        message = "";
                    }

                    if (drawButton(
                        (Rectangle){670, 445, 130, 50},
                        "NEXT")) {

                        if (teamSelected <
                            player.characterCount - 1)
                            teamSelected++;

                        message = "";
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

                            message = "Team updated!";

                        } else if (result == -3) {

                            message = "Hero already in team!";

                        } else {

                            message = "Invalid selection!";
                        }
                    }
                }

                centerText(
                    message,
                    600, 18, LIGHTGRAY
                );

                if (drawButton(
                    (Rectangle){350, 625, 300, 50},
                    "BACK TO MENU")) {

                    message = "";
                    screen = MENU;
                }

                break;

            // =========================
            // BATTLE ARENA
            // =========================

            case BATTLE: {

                EnemyType stageType =
                    getStageType(previewStage);

                centerText(
                    "BATTLE ARENA",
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

                    message = "";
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

    CloseWindow();

    return 0;
}