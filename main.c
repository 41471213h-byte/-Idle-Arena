#include "raylib.h"
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"
#include "progression.h"

#define SCREEN_WIDTH 1000
#define SCREEN_HEIGHT 700

typedef enum {
    MENU,
    BATTLE,
    CHARACTERS,
    SUMMON,
    UPGRADE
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

    DrawText(text, (SCREEN_WIDTH - width) / 2,
             y, fontSize, color);
}

// Clickable button
bool drawButton(Rectangle rect, const char *text) {

    bool hover = CheckCollisionPointRec(
        GetMousePosition(), rect
    );

    DrawRectangleRec(rect,
        hover ? hoverColor : buttonColor);

    DrawRectangleLinesEx(rect, 2, goldColor);

    int fontSize = 24;
    int width = MeasureText(text, fontSize);

    DrawText(text,
        (int)(rect.x + (rect.width - width) / 2),
        (int)(rect.y + (rect.height - fontSize) / 2),
        fontSize, goldColor);

    return hover &&
           IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// Rarity color
Color getRarityColor(Rarity rarity) {

    switch (rarity) {
        case R:   return SKYBLUE;
        case SR:  return PURPLE;
        case SSR: return GOLD;
        default:  return WHITE;
    }
}

// Rarity name
const char *getRarityName(Rarity rarity) {

    switch (rarity) {
        case R:   return "R";
        case SR:  return "SR";
        case SSR: return "SSR";
        default:  return "?";
    }
}

// Player information
void drawPlayerInfo(Player player) {

    DrawText(TextFormat("Lv. %d", player.level),
             30, 25, 22, WHITE);

    DrawText(TextFormat("Gold: %d", player.gold),
             350, 25, 22, goldColor);

    DrawText(TextFormat("Tickets: %d", player.tickets),
             750, 25, 22, WHITE);
}

// Draw a character card
void drawCardUI(Character card, int x, int y) {

    Color rarityColor = getRarityColor(card.rarity);

    Rectangle rect = {x, y, 220, 280};

    DrawRectangleRec(rect, buttonColor);
    DrawRectangleLinesEx(rect, 3, rarityColor);

    DrawText(getRarityName(card.rarity),
             x + 15, y + 15, 28, rarityColor);

    DrawText(card.name,
             x + 15, y + 60, 25, WHITE);

    DrawText(TextFormat("Level: %d", card.level),
             x + 15, y + 100, 20, WHITE);

    DrawText(TextFormat("HP: %d", card.maxHp),
             x + 15, y + 130, 20, GREEN);

    DrawText(TextFormat("ATK: %d", card.attack),
             x + 15, y + 160, 20, RED);

    DrawText(TextFormat("DEF: %d", card.defense),
             x + 15, y + 190, 20, SKYBLUE);

    DrawText(TextFormat("SPD: %d", card.speed),
             x + 15, y + 220, 20, YELLOW);

    DrawText(TextFormat("CRIT: %d%%", card.critRate),
             x + 15, y + 250, 18, WHITE);
}

// Main function
int main(void) {

    srand((unsigned int)time(NULL));

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT,
               "Idle Arena");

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

    GameScreen screen = MENU;

    bool running = true;

    int lastDraw = -1;
    int selected = 0;

    const char *message = "";

    while (!WindowShouldClose() && running) {

        BeginDrawing();
        ClearBackground(background);

        drawPlayerInfo(player);

        switch (screen) {

            // =========================
            // MAIN MENU
            // =========================
            case MENU:

                centerText("IDLE ARENA",
                           85, 60, goldColor);

                centerText("Fantasy Card Battle RPG",
                           155, 24, LIGHTGRAY);

                if (drawButton(
                    (Rectangle){350, 220, 300, 60},
                    "START BATTLE")) {

                    screen = BATTLE;
                }

                if (drawButton(
                    (Rectangle){350, 295, 300, 60},
                    "CHARACTERS")) {

                    selected = 0;
                    screen = CHARACTERS;
                }

                if (drawButton(
                    (Rectangle){350, 370, 300, 60},
                    "SUMMON")) {

                    message = "";
                    screen = SUMMON;
                }

                if (drawButton(
                    (Rectangle){350, 445, 300, 60},
                    "UPGRADE")) {

                    selected = 0;
                    message = "";
                    screen = UPGRADE;
                }

                if (drawButton(
                    (Rectangle){350, 520, 300, 60},
                    "EXIT GAME")) {

                    running = false;
                }

                centerText("Version 0.2",
                           650, 18, GRAY);

                break;

            // =========================
            // SUMMON SYSTEM
            // =========================
            case SUMMON:

                centerText("HERO SUMMON",
                           80, 40, goldColor);

                if (lastDraw >= 0) {

                    drawCardUI(
                        player.collection[lastDraw],
                        390, 150
                    );

                } else {

                    DrawRectangle(390, 150, 220,
                                  280, buttonColor);

                    DrawRectangleLinesEx(
                        (Rectangle){390, 150, 220, 280},
                        3, goldColor
                    );

                    centerText("?", 220, 100, goldColor);
                }

                centerText(
                    "R: 70%   SR: 25%   SSR: 5%",
                    450, 22, LIGHTGRAY
                );

                centerText(message, 480, 20, WHITE);

                if (drawButton(
                    (Rectangle){300, 515, 400, 55},
                    player.tickets > 0
                    ? "SUMMON - 1 Ticket"
                    : "SUMMON - 200 Gold")) {

                    int result = drawCard(&player);

                    if (result >= 0) {
                        lastDraw = result;
                        message = "Summon successful!";
                    }
                    else if (result == -1) {
                        message = "Collection is full!";
                    }
                    else {
                        message = "Not enough resources!";
                    }
                }

                if (drawButton(
                    (Rectangle){350, 610, 300, 55},
                    "BACK TO MENU")) {

                    screen = MENU;
                }

                break;

            // =========================
            // CHARACTER COLLECTION
            // =========================
            case CHARACTERS:

                centerText("CHARACTER COLLECTION",
                           80, 36, goldColor);

                if (player.characterCount == 0) {

                    centerText("No characters yet.",
                               300, 30, LIGHTGRAY);

                    centerText("Summon a hero first!",
                               345, 24, LIGHTGRAY);

                } else {

                    drawCardUI(
                        player.collection[selected],
                        390, 160
                    );

                    centerText(
                        TextFormat("%d / %d",
                            selected + 1,
                            player.characterCount),
                        460, 24, WHITE
                    );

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
                        (Rectangle){350, 510, 300, 55},
                        "UPGRADE")) {

                        message = "";
                        screen = UPGRADE;
                    }
                }

                if (drawButton(
                    (Rectangle){350, 610, 300, 55},
                    "BACK TO MENU")) {

                    screen = MENU;
                }

                break;

            // =========================
            // UPGRADE SYSTEM
            // =========================
            case UPGRADE:

                centerText("HERO UPGRADE",
                           80, 40, goldColor);

                if (player.characterCount == 0) {

                    centerText("No characters available.",
                               300, 28, LIGHTGRAY);

                } else {

                    drawCardUI(
                        player.collection[selected],
                        390, 145
                    );

                    if (drawButton(
                        (Rectangle){200, 250, 140, 55},
                        "PREV")) {

                        if (selected > 0)
                            selected--;

                        message = "";
                    }

                    if (drawButton(
                        (Rectangle){660, 250, 140, 55},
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
                        445, 20, GREEN
                    );

                    centerText(message, 480, 20, WHITE);

                    if (drawButton(
                        (Rectangle){300, 515, 400, 55},
                        TextFormat("UPGRADE - %d Gold", cost))) {

                        int result = upgradeCharacter(
                            &player, selected
                        );

                        if (result == 1)
                            message = "Upgrade successful!";
                        else if (result == -2)
                            message = "Maximum level reached!";
                        else if (result == -3)
                            message = "Not enough gold!";
                        else
                            message = "Invalid character!";
                    }
                }

                if (drawButton(
                    (Rectangle){350, 610, 300, 55},
                    "BACK TO MENU")) {

                    screen = MENU;
                }

                break;

            // =========================
            // BATTLE PLACEHOLDER
            // =========================
            case BATTLE:

                centerText("BATTLE ARENA",
                           80, 40, goldColor);

                centerText(
                    TextFormat("Stage %d / %d",
                        player.stage, MAX_STAGE),
                    140, 24, WHITE
                );

                DrawRectangle(400, 190, 200, 160,
                              DARKGRAY);

                centerText("ENEMY", 255, 30, WHITE);

                for (int i = 0; i < TEAM_SIZE; i++) {

                    int x = 170 + i * 230;

                    DrawRectangle(x, 390, 200, 150,
                                  buttonColor);

                    DrawRectangleLines(
                        x, 390, 200, 150, goldColor
                    );

                    DrawText(
                        TextFormat("HERO %d", i + 1),
                        x + 50, 450, 24, WHITE
                    );
                }

                if (drawButton(
                    (Rectangle){350, 610, 300, 55},
                    "BACK TO MENU")) {

                    screen = MENU;
                }

                break;
        }

        EndDrawing();
    }

    CloseWindow();

    return 0;
}