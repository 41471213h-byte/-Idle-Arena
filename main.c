#include "raylib.h"
#include <stdbool.h>

#define SCREEN_WIDTH 1000
#define SCREEN_HEIGHT 700

// Game pages
typedef enum {
    MENU,
    BATTLE,
    CHARACTERS
} GameScreen;

// Player data
typedef struct {
    int level;
    int exp;
    int gold;
    int tickets;
    int stage;
} Player;

// Game colors
Color background = {16, 20, 31, 255};
Color buttonColor = {38, 50, 71, 255};
Color hoverColor = {65, 83, 110, 255};
Color goldColor = {239, 202, 128, 255};

// Draw centered text
void centerText(const char *text, int y,
                int fontSize, Color color) {

    int width = MeasureText(text, fontSize);

    DrawText(text, (SCREEN_WIDTH - width) / 2,
             y, fontSize, color);
}

// Create a clickable button
bool drawButton(Rectangle rect, const char *text) {

    Vector2 mouse = GetMousePosition();

    bool hover = CheckCollisionPointRec(mouse, rect);

    DrawRectangleRec(rect,
        hover ? hoverColor : buttonColor);

    DrawRectangleLinesEx(rect, 2, goldColor);

    int fontSize = 24;
    int width = MeasureText(text, fontSize);

    DrawText(text,
        (int)(rect.x + (rect.width - width) / 2),
        (int)(rect.y + (rect.height - fontSize) / 2),
        fontSize,
        goldColor);

    return hover &&
           IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// Main function
int main(void) {

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT,
               "Idle Arena");

    SetTargetFPS(60);

    Player player = {1, 0, 500, 3, 1};

    GameScreen screen = MENU;

    bool running = true;

    while (!WindowShouldClose() && running) {

        BeginDrawing();

        ClearBackground(background);

        switch (screen) {

            case MENU:

                centerText("IDLE ARENA",
                           100, 60, goldColor);

                centerText("Fantasy Card Battle RPG",
                           180, 24, LIGHTGRAY);

                if (drawButton(
                    (Rectangle){350, 270, 300, 65},
                    "START GAME")) {

                    screen = BATTLE;
                }

                if (drawButton(
                    (Rectangle){350, 360, 300, 65},
                    "CHARACTERS")) {

                    screen = CHARACTERS;
                }

                if (drawButton(
                    (Rectangle){350, 450, 300, 65},
                    "EXIT GAME")) {

                    running = false;
                }

                centerText("Version 0.1",
                           650, 18, GRAY);

                break;

            case BATTLE:

                centerText("BATTLE ARENA",
                           50, 40, goldColor);

                DrawText(TextFormat("Stage: %d",
                         player.stage),
                         40, 30, 24, WHITE);

                DrawText(TextFormat("Gold: %d",
                         player.gold),
                         800, 30, 24, goldColor);

                // Enemy placeholder
                DrawRectangle(400, 130, 200, 180,
                              DARKGRAY);

                centerText("ENEMY",
                           200, 30, WHITE);

                // Player card placeholders
                for (int i = 0; i < 3; i++) {

                    int x = 170 + i * 230;

                    DrawRectangle(x, 380, 200, 160,
                                  buttonColor);

                    DrawRectangleLines(
                        x, 380, 200, 160, goldColor);

                    DrawText(TextFormat("HERO %d",
                             i + 1),
                             x + 50, 440, 24, WHITE);
                }

                if (drawButton(
                    (Rectangle){350, 600, 300, 55},
                    "BACK TO MENU")) {

                    screen = MENU;
                }

                break;

            case CHARACTERS:

                centerText("CHARACTER COLLECTION",
                           70, 36, goldColor);

                centerText("Coming Soon",
                           300, 30, LIGHTGRAY);

                if (drawButton(
                    (Rectangle){350, 600, 300, 55},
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