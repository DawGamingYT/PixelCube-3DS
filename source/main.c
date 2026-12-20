#include <3ds.h>
#include <citro2d.h>
#include <stdbool.h>

#define SCREEN_W 400
#define SCREEN_H 240

typedef struct {
    float x, y, w, h;
    float vx, vy;
    bool onGround;
} Player;

typedef struct {
    float x, y, w, h;
    u32 color;
} Rect;

bool checkCollision(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2) {
    return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
}

// Héros : Cube vert forêt avec yeux et bouche jaunes
void drawHero(float x, float y, int facing) {
    u32 colOutline = C2D_Color32(25, 25, 38, 255);
    u32 colBody    = C2D_Color32(34, 150, 95, 255);
    u32 colYellow  = C2D_Color32(255, 238, 70, 255);

    C2D_DrawRectSolid(x, y, 0, 24, 24, colOutline);
    C2D_DrawRectSolid(x + 2, y + 2, 0, 20, 20, colBody);

    float shift = (facing == 1) ? 1.0f : -1.0f;

    // Œil gauche
    C2D_DrawRectSolid(x + 4 + shift, y + 5, 0, 6, 8, colOutline);
    C2D_DrawRectSolid(x + 5.5f + shift, y + 6.5f, 0, 3, 5, colYellow);
    // Œil droit
    C2D_DrawRectSolid(x + 14 + shift, y + 5, 0, 6, 8, colOutline);
    C2D_DrawRectSolid(x + 15.5f + shift, y + 6.5f, 0, 3, 5, colYellow);

    // Bouche droite jaune
    C2D_DrawRectSolid(x + 4 + shift, y + 16, 0, 16, 5, colOutline);
    C2D_DrawRectSolid(x + 5.5f + shift, y + 17.5f, 0, 13, 2, colYellow);
}

// Ennemi : Bloc bleu-gris avec dôme vert, visage triste et jambes animées
void drawEnemy(float x, float y, int animFrame) {
    u32 colOutline = C2D_Color32(25, 25, 38, 255);
    u32 colBody    = C2D_Color32(45, 75, 100, 255);
    u32 colDome    = C2D_Color32(65, 205, 45, 255);

    // Dôme vert sur le dessus
    C2D_DrawRectSolid(x + 8, y, 0, 10, 2, colOutline);
    C2D_DrawRectSolid(x + 6, y + 2, 0, 14, 2, colOutline);
    C2D_DrawRectSolid(x + 8, y + 2, 0, 10, 2, colDome);
    C2D_DrawRectSolid(x + 4, y + 4, 0, 18, 2, colOutline);
    C2D_DrawRectSolid(x + 6, y + 4, 0, 14, 2, colDome);

    // Corps rectangulaire bleu-gris
    float bodyY = y + 6;
    C2D_DrawRectSolid(x, bodyY, 0, 26, 14, colOutline);
    C2D_DrawRectSolid(x + 2, bodyY + 2, 0, 22, 10, colBody);

    // Visage triste
    C2D_DrawRectSolid(x + 9, bodyY + 3, 0, 2, 3, colOutline);
    C2D_DrawRectSolid(x + 15, bodyY + 3, 0, 2, 3, colOutline);
    C2D_DrawRectSolid(x + 8, bodyY + 8, 0, 10, 1.5f, colOutline);
    C2D_DrawRectSolid(x + 6.5f, bodyY + 9.5f, 0, 2, 1.5f, colOutline);
    C2D_DrawRectSolid(x + 17.5f, bodyY + 9.5f, 0, 2, 1.5f, colOutline);

    // Petites jambes animées
    float legY = bodyY + 14;
    float step = (animFrame % 20 < 10) ? 0.0f : 1.5f;
    C2D_DrawRectSolid(x + 8, legY, 0, 2, 4 - step, colOutline);
    C2D_DrawRectSolid(x + 6, legY + 3 - step, 0, 4, 1.5f, colOutline);
    C2D_DrawRectSolid(x + 16, legY, 0, 2, 2.5f + step, colOutline);
    C2D_DrawRectSolid(x + 16, legY + 1.5f + step, 0, 4, 1.5f, colOutline);
}

int main(int argc, char* argv[]) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);

    u32 colBg       = C2D_Color32(235, 240, 248, 255);
    u32 colPlatform = C2D_Color32(60, 70, 90, 255);
    u32 colGoal     = C2D_Color32(255, 200, 30, 255);

    Player p = { 30.0f, 180.0f, 24.0f, 24.0f, 0.0f, 0.0f, false };
    int facing = 1;
    int frameCount = 0;

    Rect platforms[] = {
        { 0,   220, 400, 20, colPlatform },
        { 85,  172, 85,  12, colPlatform },
        { 205, 136, 90,  12, colPlatform },
        { 105, 92,  75,  12, colPlatform },
        { 260, 68,  110, 12, colPlatform }
    };
    int numPlatforms = 5;

    Rect enemies[] = {
        { 180, 196, 26, 24, 0 },
        { 230, 112, 26, 24, 0 }
    };
    int numEnemies = 2;
    float enemyDir[] = { 1.0f, -1.0f };

    Rect goal = { 330, 46, 18, 18, colGoal };

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        u32 kHeld = hidKeysHeld();

        if (kDown & KEY_START) break;
        frameCount++;

        p.vx = 0.0f;
        if (kHeld & KEY_LEFT)  { p.vx = -2.8f; facing = -1; }
        if (kHeld & KEY_RIGHT) { p.vx =  2.8f; facing =  1; }

        if ((kDown & (KEY_A | KEY_B)) && p.onGround) {
            p.vy = -7.0f;
            p.onGround = false;
        }

        p.vy += 0.32f;
        if (p.vy > 8.0f) p.vy = 8.0f;

        p.x += p.vx;
        if (p.x < 0) p.x = 0;
        if (p.x + p.w > SCREEN_W) p.x = SCREEN_W - p.w;

        p.y += p.vy;
        p.onGround = false;

        for (int i = 0; i < numPlatforms; i++) {
            Rect plat = platforms[i];
            if (checkCollision(p.x, p.y, p.w, p.h, plat.x, plat.y, plat.w, plat.h)) {
                if (p.vy > 0 && (p.y + p.h - p.vy) <= plat.y + 4) {
                    p.y = plat.y - p.h;
                    p.vy = 0;
                    p.onGround = true;
                }
            }
        }

        enemies[0].x += enemyDir[0] * 1.1f;
        if (enemies[0].x < 130 || enemies[0].x > 340) enemyDir[0] *= -1;

        enemies[1].x += enemyDir[1] * 0.8f;
        if (enemies[1].x < 205 || enemies[1].x > 268) enemyDir[1] *= -1;

        for (int i = 0; i < numEnemies; i++) {
            if (checkCollision(p.x + 2, p.y + 2, p.w - 4, p.h - 4, enemies[i].x + 2, enemies[i].y + 4, enemies[i].w - 4, enemies[i].h - 4)) {
                p.x = 30.0f; p.y = 180.0f; p.vy = 0.0f;
            }
        }

        if (checkCollision(p.x, p.y, p.w, p.h, goal.x, goal.y, goal.w, goal.h)) {
            p.x = 30.0f; p.y = 180.0f; p.vy = 0.0f;
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, colBg);
        C2D_SceneBegin(top);

        for (int i = 0; i < numPlatforms; i++) {
            C2D_DrawRectSolid(platforms[i].x, platforms[i].y, 0, platforms[i].w, platforms[i].h, platforms[i].color);
        }

        C2D_DrawRectSolid(goal.x, goal.y, 0, goal.w, goal.h, goal.color);

        for (int i = 0; i < numEnemies; i++) {
            drawEnemy(enemies[i].x, enemies[i].y, frameCount);
        }

        drawHero(p.x, p.y, facing);

        C3D_FrameEnd(0);
    }

    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
