#ifndef VISUAL_H
#define VISUAL_H

#include "raylib.h"
#include "game.h"
#ifndef RARITY_R
#define RARITY_R R
#endif
#ifndef RARITY_SR
#define RARITY_SR SR
#endif
#ifndef RARITY_SSR
#define RARITY_SSR SSR
#endif

#define VISUAL_SCREEN_WIDTH  1000
#define VISUAL_SCREEN_HEIGHT 700

typedef enum VisualBackgroundType {
    VISUAL_BG_MENU = 0,
    VISUAL_BG_BATTLE = 1,
    VISUAL_BG_SUMMON = 2
} VisualBackgroundType;

typedef enum VisualSoundType {
    VISUAL_SOUND_ATTACK = 0,
    VISUAL_SOUND_SUMMON = 1,
    VISUAL_SOUND_VICTORY = 2,
    VISUAL_SOUND_DEFEAT = 3
} VisualSoundType;

void loadVisualAssets(void);
void unloadVisualAssets(void);

void drawGameBackground(int backgroundType);
void drawHeroPortrait(CharacterClass type, Rectangle rect);
void drawEnemyPortrait(const char *enemyName, Rectangle rect);
void drawHealthBar(Rectangle rect, int hp, int maxHp);

void spawnDamageText(Vector2 position, int damage, Color color);
void updateVisualEffects(float deltaTime);
void drawVisualEffects(void);

void startSummonEffect(Rarity rarity);
void drawSummonEffect(Rectangle rect);

void playGameSound(int soundType);

#endif /* VISUAL_H */