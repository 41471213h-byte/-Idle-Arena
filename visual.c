#include "visual.h"
#include <ctype.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HERO_COUNT        6
#define ENEMY_COUNT       10
#define BG_COUNT          3
#define SOUND_COUNT       4
#define MAX_DAMAGE_TEXTS  64
#define MAX_SUMMON_PARTS  64

typedef struct DamageText {
    bool active;
    Vector2 pos;
    float vy;
    float age;
    float lifetime;
    int damage;
    Color color;
} DamageText;

typedef struct SummonParticle {
    bool active;
    bool isBlock;     /* true = blocky square/cube-like tile, false = glowing orb */
    float normX;      /* 0.0 ~ 1.0 relative to rect width */
    float normY;      /* 0.0 ~ 1.0 relative to rect height */
    float vx;         /* normalized units per second */
    float vy;         /* normalized units per second */
    float size;       /* pixel size or radius */
    float rotation;   /* degrees */
    float rotSpeed;   /* degrees per second */
    float life;
    float maxLife;
} SummonParticle;

typedef struct SummonEffectState {
    bool active;
    Rarity rarity;
    float timer;
    float duration;
    float beamPhase;
    SummonParticle particles[MAX_SUMMON_PARTS];
} SummonEffectState;

static Texture2D gHeroTextures[HERO_COUNT];
static bool gHeroLoaded[HERO_COUNT];
static const char *gHeroLabels[HERO_COUNT] = {
    "Warrior",
    "Mage",
    "Assassin",
    "Guardian",
    "Archer",
    "Priest"
};
static const char *gHeroPaths[HERO_COUNT] = {
    "assets/characters/warrior.png",
    "assets/characters/mage.png",
    "assets/characters/assassin.png",
    "assets/characters/guardian.png",
    "assets/characters/archer.png",
    "assets/characters/priest.png"
};

static Texture2D gEnemyTextures[ENEMY_COUNT];
static bool gEnemyLoaded[ENEMY_COUNT];
static const char *gEnemyNames[ENEMY_COUNT] = {
    "Goblin",
    "Skeleton",
    "Dark Mage",
    "Stone Golem",
    "Werewolf",
    "Dark Knight",
    "Orc Chief",
    "Demon King",
    "Fallen Knight",
    "Ancient Dragon"
};
static const char *gEnemyPaths[ENEMY_COUNT] = {
    "assets/enemies/goblin.png",
    "assets/enemies/skeleton.png",
    "assets/enemies/dark_mage.png",
    "assets/enemies/stone_golem.png",
    "assets/enemies/werewolf.png",
    "assets/enemies/dark_knight.png",
    "assets/enemies/orc_chief.png",
    "assets/enemies/demon_king.png",
    "assets/enemies/fallen_knight.png",
    "assets/enemies/ancient_dragon.png"
};

static Texture2D gBgTextures[BG_COUNT];
static bool gBgLoaded[BG_COUNT];
static const char *gBgLabels[BG_COUNT] = {
    "Menu",
    "Battle",
    "Summon"
};
static const char *gBgPaths[BG_COUNT] = {
    "assets/backgrounds/menu.png",
    "assets/backgrounds/battle.png",
    "assets/backgrounds/summon.png"
};

static Sound gSounds[SOUND_COUNT];
static bool gSoundLoaded[SOUND_COUNT];
static bool gAudioReady = false;
static const char *gSoundPaths[SOUND_COUNT] = {
    "assets/sounds/attack.wav",
    "assets/sounds/summon.wav",
    "assets/sounds/victory.wav",
    "assets/sounds/defeat.wav"
};

static DamageText gDamageTexts[MAX_DAMAGE_TEXTS];
static SummonEffectState gSummonEffect;
static bool gAssetsLoadedOnce = false;
static unsigned int gRngState = 0x41471213u;

/* Dark fantasy palette: deep navy, obsidian black, burnished gold */
static const Color COL_VOID_BLACK   = { 10, 13, 22, 255 };
static const Color COL_DEEP_NAVY    = { 18, 28, 52, 255 };
static const Color COL_NAVY_PANEL   = { 24, 37, 68, 235 };
static const Color COL_GOLD         = { 218, 174, 72, 255 };
static const Color COL_GOLD_BRIGHT  = { 255, 222, 122, 255 };
static const Color COL_GOLD_CORE    = { 255, 246, 196, 255 };
static const Color COL_RARITY_R     = { 68, 152, 255, 255 };
static const Color COL_RARITY_SR    = { 172, 86, 255, 255 };
static const Color COL_SR_LIGHT     = { 214, 156, 255, 255 };
static const Color COL_HP_BG        = { 22, 25, 36, 240 };
static const Color COL_HP_HIGH      = { 54, 196, 118, 255 };
static const Color COL_HP_MID       = { 232, 178, 52, 255 };
static const Color COL_HP_LOW       = { 216, 62, 68, 255 };

static float nextRand01(void) {
    gRngState = gRngState * 1664525u + 1013904223u;
    return (float)((gRngState >> 8) & 0x00FFFFFFu) / (float)0x01000000u;
}

static void toLowerTrimmed(const char *src, char *dst, size_t dstSize) {
    if (!dst || dstSize == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }

    while (*src && isspace((unsigned char)*src)) {
        src++;
    }

    size_t out = 0;
    for (size_t i = 0; src[i] != '\0' && out + 1 < dstSize; i++) {
        unsigned char c = (unsigned char)src[i];
        dst[out++] = (char)tolower(c);
    }

    while (out > 0 && isspace((unsigned char)dst[out - 1])) {
        out--;
    }
    dst[out] = '\0';
}

static int mapCharacterClassToIndex(CharacterClass type) {
    int idx = (int)type;
    if (idx >= 0 && idx < HERO_COUNT) {
        return idx;
    }
    return 0;
}

static int findEnemyIndex(const char *enemyName) {
    if (!enemyName || enemyName[0] == '\0') return -1;

    for (int i = 0; i < ENEMY_COUNT; i++) {
        if (strcmp(enemyName, gEnemyNames[i]) == 0) {
            return i;
        }
    }

    char normInput[128];
    char normCandidate[128];
    toLowerTrimmed(enemyName, normInput, sizeof(normInput));

    for (int i = 0; i < ENEMY_COUNT; i++) {
        toLowerTrimmed(gEnemyNames[i], normCandidate, sizeof(normCandidate));
        if (strcmp(normInput, normCandidate) == 0) {
            return i;
        }
    }
    return -1;
}

static void drawFallbackPortraitBox(Rectangle rect, const char *label, Color accent) {
    int x = (int)rect.x;
    int y = (int)rect.y;
    int w = (int)rect.width;
    int h = (int)rect.height;

    DrawRectangle(x, y, w, h, COL_NAVY_PANEL);
    DrawRectangleLinesEx(rect, 2.0f, accent);

    if (w >= 16 && h >= 16) {
        Rectangle inner = { rect.x + 6.0f, rect.y + 6.0f, rect.width - 12.0f, rect.height - 12.0f };
        DrawRectangleLinesEx(inner, 1.0f, COL_GOLD);
    }

    const char *text = (label && label[0] != '\0') ? label : "Unknown";
    int fontSize = 18;
    if (w < 90) fontSize = 13;
    else if (w < 140) fontSize = 15;

    int textWidth = MeasureText(text, fontSize);
    while (textWidth > (int)rect.width - 12 && fontSize > 10) {
        fontSize--;
        textWidth = MeasureText(text, fontSize);
    }

    int tx = x + (w - textWidth) / 2;
    int ty = y + (h - fontSize) / 2;
    DrawText(text, tx + 1, ty + 1, fontSize, COL_VOID_BLACK);
    DrawText(text, tx, ty, fontSize, COL_GOLD_BRIGHT);
}

static void drawTextureFitted(Texture2D tex, Rectangle rect, Color tint) {
    if (tex.id == 0 || tex.width <= 0 || tex.height <= 0) return;
    Rectangle src = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
    DrawTexturePro(tex, src, rect, (Vector2){ 0.0f, 0.0f }, 0.0f, tint);
}

static void drawCornerBlockAccents(Rectangle rect, float blockLen, float thickness, Color color) {
    float x0 = rect.x;
    float y0 = rect.y;
    float x1 = rect.x + rect.width;
    float y1 = rect.y + rect.height;

    /* Top-left */
    DrawRectangle((int)x0, (int)y0, (int)blockLen, (int)thickness, color);
    DrawRectangle((int)x0, (int)y0, (int)thickness, (int)blockLen, color);

    /* Top-right */
    DrawRectangle((int)(x1 - blockLen), (int)y0, (int)blockLen, (int)thickness, color);
    DrawRectangle((int)(x1 - thickness), (int)y0, (int)thickness, (int)blockLen, color);

    /* Bottom-left */
    DrawRectangle((int)x0, (int)(y1 - thickness), (int)blockLen, (int)thickness, color);
    DrawRectangle((int)x0, (int)(y1 - blockLen), (int)thickness, (int)blockLen, color);

    /* Bottom-right */
    DrawRectangle((int)(x1 - blockLen), (int)(y1 - thickness), (int)blockLen, (int)thickness, color);
    DrawRectangle((int)(x1 - thickness), (int)(y1 - blockLen), (int)thickness, (int)blockLen, color);
}

static void drawBlockTile(float cx, float cy, float size, float rotationDeg, Color fillCol, Color rimCol) {
    if (size < 2.0f) size = 2.0f;
    Rectangle dst = { cx, cy, size, size };
    Vector2 origin = { size * 0.5f, size * 0.5f };
    DrawRectanglePro(dst, origin, rotationDeg, fillCol);

    if (size >= 7.0f) {
        float innerSize = size * 0.62f;
        Rectangle innerDst = { cx, cy, innerSize, innerSize };
        Vector2 innerOrigin = { innerSize * 0.5f, innerSize * 0.5f };
        DrawRectanglePro(innerDst, innerOrigin, rotationDeg, rimCol);
    }
}

void loadVisualAssets(void) {
    if (gAssetsLoadedOnce) return;

    for (int i = 0; i < HERO_COUNT; i++) {
        gHeroLoaded[i] = false;
        memset(&gHeroTextures[i], 0, sizeof(Texture2D));
        if (FileExists(gHeroPaths[i])) {
            Texture2D tex = LoadTexture(gHeroPaths[i]);
            if (tex.id > 0) {
                gHeroTextures[i] = tex;
                gHeroLoaded[i] = true;
            }
        }
    }

    for (int i = 0; i < ENEMY_COUNT; i++) {
        gEnemyLoaded[i] = false;
        memset(&gEnemyTextures[i], 0, sizeof(Texture2D));
        if (FileExists(gEnemyPaths[i])) {
            Texture2D tex = LoadTexture(gEnemyPaths[i]);
            if (tex.id > 0) {
                gEnemyTextures[i] = tex;
                gEnemyLoaded[i] = true;
            }
        }
    }

    for (int i = 0; i < BG_COUNT; i++) {
        gBgLoaded[i] = false;
        memset(&gBgTextures[i], 0, sizeof(Texture2D));
        if (FileExists(gBgPaths[i])) {
            Texture2D tex = LoadTexture(gBgPaths[i]);
            if (tex.id > 0) {
                gBgTextures[i] = tex;
                gBgLoaded[i] = true;
            }
        }
    }

    gAudioReady = IsAudioDeviceReady();
    if (!gAudioReady && IsWindowReady()) {
        InitAudioDevice();
        gAudioReady = IsAudioDeviceReady();
    }

    for (int i = 0; i < SOUND_COUNT; i++) {
        gSoundLoaded[i] = false;
        memset(&gSounds[i], 0, sizeof(Sound));
        if (gAudioReady && FileExists(gSoundPaths[i])) {
            Sound s = LoadSound(gSoundPaths[i]);
            if (s.frameCount > 0) {
                gSounds[i] = s;
                gSoundLoaded[i] = true;
            }
        }
    }

    for (int i = 0; i < MAX_DAMAGE_TEXTS; i++) {
        gDamageTexts[i].active = false;
    }

    memset(&gSummonEffect, 0, sizeof(SummonEffectState));
    gAssetsLoadedOnce = true;
}

void unloadVisualAssets(void) {
    if (!gAssetsLoadedOnce) return;

    for (int i = 0; i < HERO_COUNT; i++) {
        if (gHeroLoaded[i] && gHeroTextures[i].id > 0) {
            UnloadTexture(gHeroTextures[i]);
        }
        memset(&gHeroTextures[i], 0, sizeof(Texture2D));
        gHeroLoaded[i] = false;
    }

    for (int i = 0; i < ENEMY_COUNT; i++) {
        if (gEnemyLoaded[i] && gEnemyTextures[i].id > 0) {
            UnloadTexture(gEnemyTextures[i]);
        }
        memset(&gEnemyTextures[i], 0, sizeof(Texture2D));
        gEnemyLoaded[i] = false;
    }

    for (int i = 0; i < BG_COUNT; i++) {
        if (gBgLoaded[i] && gBgTextures[i].id > 0) {
            UnloadTexture(gBgTextures[i]);
        }
        memset(&gBgTextures[i], 0, sizeof(Texture2D));
        gBgLoaded[i] = false;
    }

    for (int i = 0; i < SOUND_COUNT; i++) {
        if (gSoundLoaded[i]) {
            UnloadSound(gSounds[i]);
        }
        memset(&gSounds[i], 0, sizeof(Sound));
        gSoundLoaded[i] = false;
    }

    if (gAudioReady && IsAudioDeviceReady()) {
        CloseAudioDevice();
    }
    gAudioReady = false;
    gAssetsLoadedOnce = false;
}

void drawGameBackground(int backgroundType) {
    int idx = (backgroundType >= 0 && backgroundType < BG_COUNT) ? backgroundType : 0;
    Rectangle fullScreen = { 0.0f, 0.0f, (float)VISUAL_SCREEN_WIDTH, (float)VISUAL_SCREEN_HEIGHT };

    if (gBgLoaded[idx]) {
        drawTextureFitted(gBgTextures[idx], fullScreen, WHITE);
        DrawRectangle(0, 0, VISUAL_SCREEN_WIDTH, VISUAL_SCREEN_HEIGHT, (Color){ 8, 12, 24, 72 });
        return;
    }

    DrawRectangleGradientV(0, 0, VISUAL_SCREEN_WIDTH, VISUAL_SCREEN_HEIGHT, COL_DEEP_NAVY, COL_VOID_BLACK);

    for (int x = 0; x < VISUAL_SCREEN_WIDTH; x += 50) {
        DrawLine(x, 0, x, VISUAL_SCREEN_HEIGHT, (Color){ 218, 174, 72, 18 });
    }
    for (int y = 0; y < VISUAL_SCREEN_HEIGHT; y += 50) {
        DrawLine(0, y, VISUAL_SCREEN_WIDTH, y, (Color){ 218, 174, 72, 18 });
    }

    Rectangle frame = { 16.0f, 16.0f, (float)VISUAL_SCREEN_WIDTH - 32.0f, (float)VISUAL_SCREEN_HEIGHT - 32.0f };
    DrawRectangleLinesEx(frame, 2.0f, COL_GOLD);

    const char *tag = gBgLabels[idx];
    DrawText(tag, 32, 26, 20, (Color){ 218, 174, 72, 140 });
}

void drawHeroPortrait(CharacterClass type, Rectangle rect) {
    int idx = mapCharacterClassToIndex(type);
    if (gHeroLoaded[idx]) {
        drawTextureFitted(gHeroTextures[idx], rect, WHITE);
        DrawRectangleLinesEx(rect, 2.0f, COL_GOLD);
        return;
    }
    drawFallbackPortraitBox(rect, gHeroLabels[idx], COL_GOLD);
}

void drawEnemyPortrait(const char *enemyName, Rectangle rect) {
    int idx = findEnemyIndex(enemyName);
    if (idx >= 0 && gEnemyLoaded[idx]) {
        drawTextureFitted(gEnemyTextures[idx], rect, WHITE);
        DrawRectangleLinesEx(rect, 2.0f, (Color){ 195, 78, 78, 255 });
        return;
    }

    const char *display = (enemyName && enemyName[0] != '\0') ? enemyName : "Enemy";
    drawFallbackPortraitBox(rect, display, (Color){ 195, 78, 78, 255 });
}

void drawHealthBar(Rectangle rect, int hp, int maxHp) {
    if (rect.width <= 0.0f || rect.height <= 0.0f) return;

    int safeMax = (maxHp > 0) ? maxHp : 1;
    int clampedHp = hp;
    if (clampedHp < 0) clampedHp = 0;
    if (clampedHp > safeMax) clampedHp = safeMax;

    float ratio = (float)clampedHp / (float)safeMax;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    Color fillColor = COL_HP_HIGH;
    if (ratio <= 0.25f) {
        fillColor = COL_HP_LOW;
    } else if (ratio <= 0.55f) {
        fillColor = COL_HP_MID;
    }

    DrawRectangleRec(rect, COL_HP_BG);

    float innerPad = (rect.width > 6.0f && rect.height > 6.0f) ? 2.0f : 0.0f;
    float innerW = rect.width - innerPad * 2.0f;
    float innerH = rect.height - innerPad * 2.0f;
    if (innerW > 0.0f && innerH > 0.0f && ratio > 0.0f) {
        Rectangle fillRect = {
            rect.x + innerPad,
            rect.y + innerPad,
            innerW * ratio,
            innerH
        };
        DrawRectangleRec(fillRect, fillColor);
    }

    DrawRectangleLinesEx(rect, 1.5f, COL_GOLD);

    if (rect.height >= 14.0f && rect.width >= 44.0f) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d/%d", clampedHp, safeMax);
        int fontSize = (int)(rect.height * 0.65f);
        if (fontSize < 10) fontSize = 10;
        if (fontSize > 18) fontSize = 18;
        int tw = MeasureText(buf, fontSize);
        int tx = (int)(rect.x + (rect.width - (float)tw) * 0.5f);
        int ty = (int)(rect.y + (rect.height - (float)fontSize) * 0.5f);
        DrawText(buf, tx + 1, ty + 1, fontSize, COL_VOID_BLACK);
        DrawText(buf, tx, ty, fontSize, WHITE);
    }
}

void spawnDamageText(Vector2 position, int damage, Color color) {
    int slot = -1;
    for (int i = 0; i < MAX_DAMAGE_TEXTS; i++) {
        if (!gDamageTexts[i].active) {
            slot = i;
            break;
        }
    }

    if (slot < 0) {
        float oldestAge = -1.0f;
        slot = 0;
        for (int i = 0; i < MAX_DAMAGE_TEXTS; i++) {
            if (gDamageTexts[i].age > oldestAge) {
                oldestAge = gDamageTexts[i].age;
                slot = i;
            }
        }
    }

    gDamageTexts[slot].active = true;
    gDamageTexts[slot].pos = position;
    gDamageTexts[slot].vy = -68.0f;
    gDamageTexts[slot].age = 0.0f;
    gDamageTexts[slot].lifetime = 1.05f;
    gDamageTexts[slot].damage = damage;
    gDamageTexts[slot].color = color;
}

void updateVisualEffects(float deltaTime) {
    if (deltaTime < 0.0f) deltaTime = 0.0f;
    if (deltaTime > 0.1f) deltaTime = 0.1f;

    for (int i = 0; i < MAX_DAMAGE_TEXTS; i++) {
        if (!gDamageTexts[i].active) continue;
        gDamageTexts[i].age += deltaTime;
        if (gDamageTexts[i].age >= gDamageTexts[i].lifetime) {
            gDamageTexts[i].active = false;
            continue;
        }
        gDamageTexts[i].pos.y += gDamageTexts[i].vy * deltaTime;
        gDamageTexts[i].vy *= powf(0.35f, deltaTime);
    }

    if (gSummonEffect.active) {
        gSummonEffect.timer += deltaTime;
        gSummonEffect.beamPhase += deltaTime;

        for (int i = 0; i < MAX_SUMMON_PARTS; i++) {
            SummonParticle *p = &gSummonEffect.particles[i];
            if (!p->active) continue;
            p->life += deltaTime;
            if (p->life >= p->maxLife) {
                p->active = false;
                continue;
            }
            p->normX += p->vx * deltaTime;
            p->normY += p->vy * deltaTime;
            p->rotation += p->rotSpeed * deltaTime;
        }

        if (gSummonEffect.timer >= gSummonEffect.duration) {
            gSummonEffect.active = false;
        }
    }
}

void drawVisualEffects(void) {
    for (int i = 0; i < MAX_DAMAGE_TEXTS; i++) {
        DamageText *dt = &gDamageTexts[i];
        if (!dt->active) continue;

        float progress = dt->age / dt->lifetime;
        if (progress < 0.0f) progress = 0.0f;
        if (progress > 1.0f) progress = 1.0f;

        float alphaF = 1.0f - progress;
        unsigned char alpha = (unsigned char)(alphaF * 255.0f);

        char label[32];
        snprintf(label, sizeof(label), "-%d", dt->damage);
        if (dt->damage < 0) {
            snprintf(label, sizeof(label), "+%d", -dt->damage);
        }

        int fontSize = 24;
        int tw = MeasureText(label, fontSize);
        int x = (int)dt->pos.x - tw / 2;
        int y = (int)dt->pos.y;

        Color shadow = { 8, 10, 18, alpha };
        Color fg = { dt->color.r, dt->color.g, dt->color.b, alpha };

        DrawText(label, x + 2, y + 2, fontSize, shadow);
        DrawText(label, x, y, fontSize, fg);
    }
}

void startSummonEffect(Rarity rarity) {
    memset(&gSummonEffect, 0, sizeof(SummonEffectState));
    gSummonEffect.active = true;
    gSummonEffect.rarity = rarity;
    gSummonEffect.timer = 0.0f;
    gSummonEffect.beamPhase = 0.0f;

    int particleCount = 0;
    float blockRatio = 0.5f;
    float speedScale = 1.0f;

    if (rarity == RARITY_R) {
        gSummonEffect.duration = 1.2f;
        particleCount = 10;
        blockRatio = 0.7f;
        speedScale = 0.75f;
    } else if (rarity == RARITY_SR) {
        gSummonEffect.duration = 1.65f;
        particleCount = 34;
        blockRatio = 0.65f;
        speedScale = 1.05f;
    } else {
        /* RARITY_SSR or higher */
        gSummonEffect.duration = 2.1f;
        particleCount = MAX_SUMMON_PARTS;
        blockRatio = 0.62f;
        speedScale = 1.35f;
    }

    for (int i = 0; i < particleCount; i++) {
        SummonParticle *p = &gSummonEffect.particles[i];
        p->active = true;
        p->isBlock = (nextRand01() < blockRatio);

        /* Spawn around lower & mid card area so blocks rise through the frame */
        p->normX = 0.06f + nextRand01() * 0.88f;
        p->normY = 0.22f + nextRand01() * 0.72f;
        p->vx = (nextRand01() - 0.5f) * 0.34f * speedScale;
        p->vy = -(0.28f + nextRand01() * 0.52f) * speedScale;

        if (p->isBlock) {
            p->size = (rarity == RARITY_SSR) ? (7.0f + nextRand01() * 11.0f) : (6.0f + nextRand01() * 8.0f);
        } else {
            p->size = (rarity == RARITY_SSR) ? (3.0f + nextRand01() * 4.5f) : (2.5f + nextRand01() * 3.0f);
        }

        p->rotation = (p->isBlock && rarity == RARITY_SSR) ? (nextRand01() * 360.0f) : 0.0f;
        p->rotSpeed = p->isBlock ? ((nextRand01() - 0.5f) * 140.0f) : 0.0f;
        p->maxLife = 0.65f + nextRand01() * 0.95f;
        p->life = nextRand01() * 0.2f;
    }
}

void drawSummonEffect(Rectangle rect) {
    if (!gSummonEffect.active) return;
    if (rect.width <= 0.0f || rect.height <= 0.0f) return;

    float pulse = 0.5f + 0.5f * sinf(gSummonEffect.timer * 10.0f);
    float fastPulse = 0.5f + 0.5f * sinf(gSummonEffect.timer * 18.0f);
    float fade = 1.0f - (gSummonEffect.timer / gSummonEffect.duration);
    if (fade < 0.0f) fade = 0.0f;
    if (fade > 1.0f) fade = 1.0f;

    Rarity r = gSummonEffect.rarity;

    if (r == RARITY_R) {
        /* R: Crisp blue frame + subtle blocky corner brackets */
        DrawRectangleLinesEx(rect, 4.0f, COL_RARITY_R);
        Rectangle inner = { rect.x + 5.0f, rect.y + 5.0f, rect.width - 10.0f, rect.height - 10.0f };
        Color glow = { COL_RARITY_R.r, COL_RARITY_R.g, COL_RARITY_R.b, (unsigned char)((65.0f + 45.0f * pulse) * fade) };
        DrawRectangleLinesEx(inner, 2.0f, glow);
        drawCornerBlockAccents(rect, 16.0f, 4.0f,
                               (Color){ COL_RARITY_R.r, COL_RARITY_R.g, COL_RARITY_R.b, (unsigned char)(230.0f * fade) });

        for (int i = 0; i < MAX_SUMMON_PARTS; i++) {
            SummonParticle *p = &gSummonEffect.particles[i];
            if (!p->active) continue;
            float pAlphaF = (1.0f - (p->life / p->maxLife)) * fade;
            if (pAlphaF <= 0.0f) continue;
            float px = rect.x + p->normX * rect.width;
            float py = rect.y + p->normY * rect.height;
            unsigned char a = (unsigned char)(pAlphaF * 180.0f);
            if (p->isBlock) {
                drawBlockTile(px, py, p->size * 0.8f, 0.0f,
                              (Color){ COL_RARITY_R.r, COL_RARITY_R.g, COL_RARITY_R.b, a },
                              (Color){ 165, 212, 255, a });
            } else {
                DrawCircle((int)px, (int)py, p->size, (Color){ COL_RARITY_R.r, COL_RARITY_R.g, COL_RARITY_R.b, a });
            }
        }
        return;
    }

    if (r == RARITY_SR) {
        /* SR: Purple frame + multi-layered aura + blocky tiles */
        unsigned char outerAlpha = (unsigned char)((55.0f + 65.0f * pulse) * fade);
        Rectangle outerAura = { rect.x - 8.0f, rect.y - 8.0f, rect.width + 16.0f, rect.height + 16.0f };
        DrawRectangleRec(outerAura, (Color){ COL_RARITY_SR.r, COL_RARITY_SR.g, COL_RARITY_SR.b, outerAlpha });

        unsigned char midAlpha = (unsigned char)((75.0f + 75.0f * fastPulse) * fade);
        Rectangle midAura = { rect.x - 4.0f, rect.y - 4.0f, rect.width + 8.0f, rect.height + 8.0f };
        DrawRectangleRec(midAura, (Color){ COL_SR_LIGHT.r, COL_SR_LIGHT.g, COL_SR_LIGHT.b, midAlpha });

        /* Vertical/horizontal light sweep */
        float sweep = fmodf(gSummonEffect.beamPhase * 0.75f, 1.0f);
        float bandX = rect.x + sweep * rect.width;
        float bandW = rect.width * 0.16f;
        if (bandX + bandW > rect.x + rect.width) {
            bandW = (rect.x + rect.width) - bandX;
        }
        if (bandW > 2.0f) {
            DrawRectangle((int)bandX, (int)rect.y, (int)bandW, (int)rect.height,
                          (Color){ COL_SR_LIGHT.r, COL_SR_LIGHT.g, COL_SR_LIGHT.b, (unsigned char)(65.0f * fade) });
        }

        DrawRectangleLinesEx(rect, 4.0f, COL_RARITY_SR);
        Rectangle innerSr = { rect.x + 5.0f, rect.y + 5.0f, rect.width - 10.0f, rect.height - 10.0f };
        DrawRectangleLinesEx(innerSr, 2.0f, COL_SR_LIGHT);
        drawCornerBlockAccents(rect, 22.0f, 5.0f,
                               (Color){ COL_SR_LIGHT.r, COL_SR_LIGHT.g, COL_SR_LIGHT.b, (unsigned char)(245.0f * fade) });

        for (int i = 0; i < MAX_SUMMON_PARTS; i++) {
            SummonParticle *p = &gSummonEffect.particles[i];
            if (!p->active) continue;
            float pAlphaF = (1.0f - (p->life / p->maxLife)) * fade;
            if (pAlphaF <= 0.0f) continue;

            float px = rect.x + p->normX * rect.width;
            float py = rect.y + p->normY * rect.height;
            unsigned char a = (unsigned char)(pAlphaF * 225.0f);

            if (p->isBlock) {
                drawBlockTile(px, py, p->size, p->rotation * 0.35f,
                              (Color){ COL_RARITY_SR.r, COL_RARITY_SR.g, COL_RARITY_SR.b, a },
                              (Color){ COL_SR_LIGHT.r, COL_SR_LIGHT.g, COL_SR_LIGHT.b, a });
            } else {
                DrawCircle((int)px, (int)py, p->size, (Color){ COL_SR_LIGHT.r, COL_SR_LIGHT.g, COL_SR_LIGHT.b, a });
            }
        }
        return;
    }

    /* SSR: Rich multi-layered golden light beams, gold frames, and blocky + spark particles */
    unsigned char farAuraAlpha = (unsigned char)((45.0f + 55.0f * pulse) * fade);
    Rectangle farAura = { rect.x - 16.0f, rect.y - 16.0f, rect.width + 32.0f, rect.height + 32.0f };
    DrawRectangleRec(farAura, (Color){ COL_GOLD.r, COL_GOLD.g, COL_GOLD.b, farAuraAlpha });

    unsigned char nearAuraAlpha = (unsigned char)((85.0f + 95.0f * fastPulse) * fade);
    Rectangle nearAura = { rect.x - 8.0f, rect.y - 8.0f, rect.width + 16.0f, rect.height + 16.0f };
    DrawRectangleRec(nearAura, (Color){ COL_GOLD_BRIGHT.r, COL_GOLD_BRIGHT.g, COL_GOLD_BRIGHT.b, nearAuraAlpha });

    /* Dual golden light rays / beams across the card */
    float sweep1 = fmodf(gSummonEffect.beamPhase * 0.85f, 1.0f);
    float band1X = rect.x + sweep1 * rect.width;
    float band1W = rect.width * 0.24f;
    if (band1X + band1W > rect.x + rect.width) {
        band1W = (rect.x + rect.width) - band1X;
    }
    if (band1W > 2.0f) {
        DrawRectangle((int)band1X, (int)rect.y, (int)band1W, (int)rect.height,
                      (Color){ COL_GOLD_BRIGHT.r, COL_GOLD_BRIGHT.g, COL_GOLD_BRIGHT.b, (unsigned char)(95.0f * fade) });
    }

    float sweep2 = fmodf(1.0f - fmodf(gSummonEffect.beamPhase * 0.55f, 1.0f), 1.0f);
    float band2X = rect.x + sweep2 * rect.width;
    float band2W = rect.width * 0.12f;
    if (band2X + band2W > rect.x + rect.width) {
        band2W = (rect.x + rect.width) - band2X;
    }
    if (band2W > 2.0f) {
        DrawRectangle((int)band2X, (int)rect.y, (int)band2W, (int)rect.height,
                      (Color){ COL_GOLD_CORE.r, COL_GOLD_CORE.g, COL_GOLD_CORE.b, (unsigned char)(115.0f * fade) });
    }

    /* Horizontal golden aura band near center */
    float midBandH = rect.height * (0.14f + 0.06f * pulse);
    float midBandY = rect.y + rect.height * 0.5f - midBandH * 0.5f;
    DrawRectangle((int)rect.x, (int)midBandY, (int)rect.width, (int)midBandH,
                  (Color){ COL_GOLD_BRIGHT.r, COL_GOLD_BRIGHT.g, COL_GOLD_BRIGHT.b, (unsigned char)(55.0f * fade) });

    /* Outer & inner gold frames + bold corner blocks */
    DrawRectangleLinesEx(rect, 5.0f, COL_GOLD_BRIGHT);
    Rectangle innerGold = { rect.x + 6.0f, rect.y + 6.0f, rect.width - 12.0f, rect.height - 12.0f };
    DrawRectangleLinesEx(innerGold, 2.5f, COL_GOLD);
    drawCornerBlockAccents(rect, 28.0f, 6.0f,
                           (Color){ COL_GOLD_CORE.r, COL_GOLD_CORE.g, COL_GOLD_CORE.b, (unsigned char)(255.0f * fade) });

    for (int i = 0; i < MAX_SUMMON_PARTS; i++) {
        SummonParticle *p = &gSummonEffect.particles[i];
        if (!p->active) continue;
        float lifeRatio = p->life / p->maxLife;
        if (lifeRatio < 0.0f) lifeRatio = 0.0f;
        if (lifeRatio > 1.0f) lifeRatio = 1.0f;
        float pAlphaF = (1.0f - lifeRatio) * fade;
        if (pAlphaF <= 0.0f) continue;

        float px = rect.x + p->normX * rect.width;
        float py = rect.y + p->normY * rect.height;
        unsigned char pAlpha = (unsigned char)(pAlphaF * 255.0f);

        if (p->isBlock) {
            drawBlockTile(px, py, p->size, p->rotation,
                          (Color){ COL_GOLD.r, COL_GOLD.g, COL_GOLD.b, pAlpha },
                          (Color){ COL_GOLD_CORE.r, COL_GOLD_CORE.g, COL_GOLD_CORE.b, pAlpha });
        } else {
            DrawCircle((int)px, (int)py, p->size, (Color){ COL_GOLD_BRIGHT.r, COL_GOLD_BRIGHT.g, COL_GOLD_BRIGHT.b, pAlpha });
            DrawCircle((int)px, (int)py, p->size * 0.45f, (Color){ COL_GOLD_CORE.r, COL_GOLD_CORE.g, COL_GOLD_CORE.b, pAlpha });
        }
    }
}

void playGameSound(int soundType) {
    if (!gAudioReady || !IsAudioDeviceReady()) return;
    if (soundType < 0 || soundType >= SOUND_COUNT) return;
    if (!gSoundLoaded[soundType]) return;

    PlaySound(gSounds[soundType]);
}