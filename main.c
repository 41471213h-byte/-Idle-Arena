#include "raylib.h"
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>

#include "game.h"
#include "character.h"
#include "progression.h"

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

// Centered text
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

// Clickable button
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

// Rarity color
Color getRarityColor(Rarity rarity) {

    switch (rarity) {

        case R:
            return SKYBLUE;

        case SR:
            return PURPLE;

        case SSR:
            return GOLD;

        default:
            return WHITE;
    }
}

// Rarity name
const char *getRarityName(Rarity rarity) {

    switch (rarity) {

        case R:
            return "R";

        case SR:
            return "SR";

        case SSR:
            return "SSR";

        default:
            return "?";
    }
}

// Player information
void drawPlayerInfo(const Player *player) {

    DrawText(
        TextFormat("Lv. %d", player->level),
        30, 25, 22, WHITE
    );

    DrawText(
        TextFormat("Gold: %d", player->gold),
        230, 25, 22, goldColor
    );

    DrawText(
        TextFormat("Tickets: %d", player->tickets),
        480, 25, 22, WHITE
    );

    DrawText(
        TextFormat("Stage: %d", player->stage),
        780, 25, 22, WHITE
    );
}

// Full character card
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

    DrawText(
        card.name,
        x + 15, y + 50, 25, WHITE
    );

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

// Small team card
void drawTeamCard(Character card, int x, int y) {

    Color rarityColor = getRarityColor(card.rarity);

    DrawRectangle(
        x, y, 240, 130, buttonColor
    );

    DrawRectangleLinesEx(
        (Rectangle){x, y, 240, 130},
        2,
        rarityColor
    );

    DrawText(
        TextFormat("%s  %s",
            getRarityName(card.rarity),
            card.name),
        x + 12, y + 12, 22, rarityColor
    );

    DrawText(
        TextFormat("Lv.%d  CP:%d",
            card.level,
            getCombatPower(card)),
        x + 12, y + 45, 20, WHITE
    );

    DrawText(
        TextFormat("HP:%d  ATK:%d",
            card.maxHp,
            card.attack),
        x + 12, y + 75, 18, GREEN
    );

    DrawText(
        TextFormat("DEF:%d  SPD:%d",
            card.defense,
            card.speed),
        x + 12, y + 100, 18, WHITE
    );
}

// Main function
int main(void) {

    srand((unsigned int)time(NULL));

    InitWindow(
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        "Idle Arena"
    );

    SetTargetFPS(60);

    // Initialize player
    Player player = {
        .level = 1,
        .exp = 0,
        .gold = 500,
        .tickets = 3,
        .stage = 1,
        .characterCount = 0,
        .team = {-1, -1, -1}
    };

    // Give three starter characters
    initCharacters(&player);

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

                        screen = BATTLE;

                    } else {

                        message = "Select a team first!";
                    }
                }

                if (drawButton(
                    (Rectangle){350, 270, 300, 55},
                    "CHARACTERS")) {

                    selected = 0;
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
                    "Version 0.3",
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
                        3,
                        goldColor
                    );

                    centerText(
                        "?",
                        220, 100, goldColor
                    );
                }

                centerText(
                    "R:70%   SR:25%   SSR:5%",
                    465, 22, LIGHTGRAY
                );

                centerText(
                    message,
                    495, 20, WHITE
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
                            &player, selected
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

                // Three team slots
                for (int i = 0; i < TEAM_SIZE; i++) {

                    int x = 110 + i * 270;

                    Rectangle slot = {
                        x, 165, 240, 130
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
                            x + 50, 215,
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

                // Remove selected slot member
                if (drawButton(
                    (Rectangle){350, 310, 300, 40},
                    "REMOVE MEMBER")) {

                    removeTeamMember(
                        &player, selectedSlot
                    );

                    message = "Member removed!";
                }

                centerText(
                    TextFormat(
                        "Select hero for Slot %d",
                        selectedSlot + 1
                    ),
                    365, 22, goldColor
                );

                if (player.characterCount > 0) {

                    drawTeamCard(
                        player.collection[teamSelected],
                        380, 400
                    );

                    if (drawButton(
                        (Rectangle){200, 435, 130, 50},
                        "PREV")) {

                        if (teamSelected > 0)
                            teamSelected--;

                        message = "";
                    }

                    if (drawButton(
                        (Rectangle){670, 435, 130, 50},
                        "NEXT")) {

                        if (teamSelected <
                            player.characterCount - 1)
                            teamSelected++;

                        message = "";
                    }

                    if (drawButton(
                        (Rectangle){350, 545, 300, 45},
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
                    595, 18, LIGHTGRAY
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
            case BATTLE:

                centerText(
                    "BATTLE ARENA",
                    75, 40, goldColor
                );

                centerText(
                    TextFormat(
                        "Stage %d / %d",
                        player.stage,
                        MAX_STAGE
                    ),
                    130, 24, WHITE
                );

                // Enemy placeholder
                DrawRectangle(
                    400, 180, 200, 160,
                    DARKGRAY
                );

                centerText(
                    "ENEMY",
                    240, 30, WHITE
                );

                centerText(
                    "VS",
                    355, 28, goldColor
                );

                // Display selected team
                for (int i = 0; i < TEAM_SIZE; i++) {

                    int x = 110 + i * 270;

                    int index = player.team[i];

                    if (index >= 0 &&
                        index < player.characterCount) {

                        drawTeamCard(
                            player.collection[index],
                            x, 405
                        );

                    } else {

                        DrawRectangle(
                            x, 405, 240, 130,
                            buttonColor
                        );

                        DrawText(
                            "EMPTY",
                            x + 75, 455, 25,
                            LIGHTGRAY
                        );
                    }
                }

                centerText(
                    TextFormat(
                        "Team Power: %d",
                        getTeamPower(&player)
                    ),
                    555, 22, goldColor
                );

                if (drawButton(
                    (Rectangle){350, 615, 300, 55},
                    "BACK TO MENU")) {

                    message = "";
                    screen = MENU;
                }

                break;
        }

        EndDrawing();
    }

    CloseWindow();

    return 0;
}