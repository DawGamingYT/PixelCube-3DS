#include <3ds.h>
#include <citro2d.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define TOP_W 400
#define TOP_H 240
#define MAX_P 12
#define MAX_E 10
#define SRATE 22050

typedef struct { float x, y, w, h, vx, vy; bool onGround; } Player;
typedef struct { float x, y, w, h; } Rect;
typedef struct { float x, y, w, h, minX, maxX, speed; bool alive; } Enemy;
typedef struct { float x, y, w, h, vx, vy; int hp, maxHp, invuln, jumpT; } Boss;
typedef enum { ST_TITLE, ST_PLAY, ST_WIN } State;

bool audioReady = false;
ndspWaveBuf bgmBuf, sfxBuf;
s16 *bgmData = NULL, *sfxData = NULL;
int curTrack = -1;

void initAudio(void) {
    if (R_FAILED(ndspInit())) { audioReady = false; return; }
    bgmData = (s16*)linearAlloc(SRATE * 4 * sizeof(s16));
    sfxData = (s16*)linearAlloc(SRATE * sizeof(s16));
    if (!bgmData || !sfxData) { ndspExit(); audioReady = false; return; }
    audioReady = true;
    ndspSetOutputMode(NDSP_OUTPUT_MONO);
    for (int ch = 0; ch < 2; ch++) {
        ndspChnReset(ch);
        ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
        ndspChnSetRate(ch, SRATE);
        ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);
        float mix[12] = { (ch == 0) ? 0.35f : 0.65f, (ch == 0) ? 0.35f : 0.65f, 0 };
        ndspChnSetMix(ch, mix);
    }
}

void playBGM(int track) {
    if (!audioReady || !bgmData || curTrack == track) return;
    curTrack = track;
    ndspChnWaveBufClear(0);
    const float m0[8] = {261.6f, 329.6f, 392.0f, 523.3f, 392.0f, 329.6f, 349.2f, 392.0f};
    const float m1[8] = {329.6f, 329.6f, 392.0f, 440.0f, 392.0f, 329.6f, 293.7f, 261.6f};
    const float m2[8] = {146.8f, 155.6f, 146.8f, 174.6f, 146.8f, 155.6f, 196.0f, 185.0f};
    const float* notes = (track == 0) ? m0 : (track == 1) ? m1 : m2;
    int noteLen = SRATE / 4;
    int total = noteLen * 8;
    for (int n = 0; n < 8; n++) {
        float f = notes[n];
        for (int i = 0; i < noteLen; i++) {
            float env = (i < noteLen * 0.85f) ? 1.0f : 0.0f;
            float sq = (sinf(2.0f * M_PI * f * i / SRATE) >= 0.0f) ? 1.0f : -1.0f;
            bgmData[n * noteLen + i] = (s16)(6500.0f * env * sq);
        }
    }
    DSP_FlushDataCache(bgmData, total * sizeof(s16));
    memset(&bgmBuf, 0, sizeof(ndspWaveBuf));
    bgmBuf.data_vaddr = bgmData;
    bgmBuf.nsamples = total;
    bgmBuf.looping = true;
    ndspChnWaveBufAdd(0, &bgmBuf);
}

void playSFX(int id) {
    if (!audioReady || !sfxData) return;
    ndspChnWaveBufClear(1);
    int len = (id == 2) ? (SRATE / 2) : (SRATE / 6);
    for (int i = 0; i < len; i++) {
        float t = (float)i / len;
        float f = (id == 0) ? (320.0f + 420.0f * t) : (id == 1) ? (520.0f - 360.0f * t) : (440.0f + 440.0f * ((int)(t * 4) % 2));
        float sq = (sinf(2.0f * M_PI * f * i / SRATE) >= 0.0f) ? 1.0f : -1.0f;
        sfxData[i] = (s16)(14000.0f * (1.0f - t) * sq);
    }
    DSP_FlushDataCache(sfxData, len * sizeof(s16));
    memset(&sfxBuf, 0, sizeof(ndspWaveBuf));
    sfxBuf.data_vaddr = sfxData;
    sfxBuf.nsamples = len;
    ndspChnWaveBufAdd(1, &sfxBuf);
}

bool hit(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2) {
    return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
}

void drawHero(float x, float y, int f, int skin) {
    u32 out = C2D_Color32(25,25,38,255), body = C2D_Color32(34,150,95,255), face = C2D_Color32(255,238,70,255);
    if (skin == 1)      { body = C2D_Color32(235,180,30,255); face = C2D_Color32(255,255,255,255); }
    else if (skin == 2) { body = C2D_Color32(35,175,230,255); face = C2D_Color32(255,245,90,255); }
    else if (skin == 3) { body = C2D_Color32(220,60,65,255);  face = C2D_Color32(255,225,70,255); }
    C2D_DrawRectSolid(x, y, 0, 24, 24, out); C2D_DrawRectSolid(x+2, y+2, 0, 20, 20, body);
    float s = (f == 1) ? 1.0f : -1.0f;
    C2D_DrawRectSolid(x+4+s, y+5, 0, 6, 8, out); C2D_DrawRectSolid(x+5.5f+s, y+6.5f, 0, 3, 5, face);
    C2D_DrawRectSolid(x+14+s, y+5, 0, 6, 8, out); C2D_DrawRectSolid(x+15.5f+s, y+6.5f, 0, 3, 5, face);
    C2D_DrawRectSolid(x+4+s, y+16, 0, 16, 5, out); C2D_DrawRectSolid(x+5.5f+s, y+17.5f, 0, 13, 2, face);
}
void drawEnemy(float x, float y, int fr) {
    u32 out = C2D_Color32(25,25,38,255), body = C2D_Color32(45,75,100,255), dome = C2D_Color32(65,205,45,255);
    C2D_DrawRectSolid(x+8, y, 0, 10, 2, out); C2D_DrawRectSolid(x+6, y+2, 0, 14, 2, out); C2D_DrawRectSolid(x+8, y+2, 0, 10, 2, dome);
    C2D_DrawRectSolid(x+4, y+4, 0, 18, 2, out); C2D_DrawRectSolid(x+6, y+4, 0, 14, 2, dome);
    float bY = y + 6, lY = bY + 14, st = (fr % 20 < 10) ? 0.0f : 1.5f;
    C2D_DrawRectSolid(x, bY, 0, 26, 14, out); C2D_DrawRectSolid(x+2, bY+2, 0, 22, 10, body);
    C2D_DrawRectSolid(x+9, bY+3, 0, 2, 3, out); C2D_DrawRectSolid(x+15, bY+3, 0, 2, 3, out);
    C2D_DrawRectSolid(x+8, bY+8, 0, 10, 1.5f, out); C2D_DrawRectSolid(x+6.5f, bY+9.5f, 0, 2, 1.5f, out); C2D_DrawRectSolid(x+17.5f, bY+9.5f, 0, 2, 1.5f, out);
    C2D_DrawRectSolid(x+8, lY, 0, 2, 4-st, out); C2D_DrawRectSolid(x+6, lY+3-st, 0, 4, 1.5f, out);
    C2D_DrawRectSolid(x+16, lY, 0, 2, 2.5f+st, out); C2D_DrawRectSolid(x+16, lY+1.5f+st, 0, 4, 1.5f, out);
}

void drawBoss(Boss* b, int fr) {
    if (b->invuln > 0 && (b->invuln % 4 < 2)) return;
    u32 out = C2D_Color32(25,25,38,255), body = C2D_Color32(95,35,65,255), dome = C2D_Color32(65,215,50,255), crn = C2D_Color32(255,210,40,255), eye = C2D_Color32(255,70,70,255);
    float x = b->x, y = b->y, bY = y + 14, lY = bY + 30, st = (fr % 16 < 8) ? 0.0f : 3.0f;
    C2D_DrawRectSolid(x+22, y-8, 0, 20, 8, out); C2D_DrawRectSolid(x+24, y-6, 0, 4, 4, crn); C2D_DrawRectSolid(x+30, y-7, 0, 4, 5, crn); C2D_DrawRectSolid(x+36, y-6, 0, 4, 4, crn);
    C2D_DrawRectSolid(x+14, y, 0, 36, 4, out); C2D_DrawRectSolid(x+10, y+4, 0, 44, 5, out); C2D_DrawRectSolid(x+14, y+4, 0, 36, 5, dome);
    C2D_DrawRectSolid(x+6, y+9, 0, 52, 5, out); C2D_DrawRectSolid(x+10, y+9, 0, 44, 5, dome);
    C2D_DrawRectSolid(x, bY, 0, 64, 30, out); C2D_DrawRectSolid(x+3, bY+3, 0, 58, 24, body);
    C2D_DrawRectSolid(x+16, bY+8, 0, 8, 7, out); C2D_DrawRectSolid(x+18, bY+10, 0, 4, 4, eye);
    C2D_DrawRectSolid(x+40, bY+8, 0, 8, 7, out); C2D_DrawRectSolid(x+42, bY+10, 0, 4, 4, eye);
    C2D_DrawRectSolid(x+18, bY+20, 0, 28, 3, out); C2D_DrawRectSolid(x+15, bY+22, 0, 4, 3, out); C2D_DrawRectSolid(x+45, bY+22, 0, 4, 3, out);
    C2D_DrawRectSolid(x+16, lY, 0, 6, 10-st, out); C2D_DrawRectSolid(x+12, lY+7-st, 0, 12, 3, out);
    C2D_DrawRectSolid(x+42, lY, 0, 6, 7+st, out); C2D_DrawRectSolid(x+42, lY+4+st, 0, 12, 3, out);
}

void loadLvl(int l, Player* p, Rect* pl, int* nP, Enemy* e, int* nE, Rect* g, Boss* b) {
    *p = (Player){24, 180, 24, 24, 0, 0, false}; b->hp = 0;
    if (l == 1) {
        *nP = 5; pl[0]=(Rect){0,220,400,20}; pl[1]=(Rect){85,172,85,12}; pl[2]=(Rect){205,136,90,12}; pl[3]=(Rect){105,92,75,12}; pl[4]=(Rect){260,68,110,12};
        *nE = 2; e[0]=(Enemy){180,196,26,24,120,340,1.1f,true}; e[1]=(Enemy){220,112,26,24,205,268,0.8f,true}; *g=(Rect){330,46,18,18};
    } else if (l == 2) {
        *nP = 6; pl[0]=(Rect){0,220,130,20}; pl[1]=(Rect){170,220,230,20}; pl[2]=(Rect){60,165,70,12}; pl[3]=(Rect){175,130,75,12}; pl[4]=(Rect){290,165,75,12}; pl[5]=(Rect){280,85,95,12};
        *nE = 3; e[0]=(Enemy){200,196,26,24,175,360,1.3f,true}; e[1]=(Enemy){180,106,26,24,175,224,0.7f,true}; e[2]=(Enemy){300,141,26,24,290,339,0.7f,true}; *g=(Rect){335,63,18,18};
    } else if (l == 3) {
        *nP = 6; pl[0]=(Rect){0,220,90,20}; pl[1]=(Rect){120,185,65,12}; pl[2]=(Rect){220,150,65,12}; pl[3]=(Rect){120,115,65,12}; pl[4]=(Rect){20,80,65,12}; pl[5]=(Rect){150,55,190,12};
        *nE = 3; e[0]=(Enemy){170,31,26,24,155,250,1.1f,true}; e[1]=(Enemy){260,31,26,24,230,310,-1.2f,true}; e[2]=(Enemy){125,91,26,24,120,159,0.7f,true}; *g=(Rect){310,33,18,18};
    } else if (l == 4) {
        *nP = 7; pl[0]=(Rect){0,220,80,20}; pl[1]=(Rect){310,220,90,20}; pl[2]=(Rect){110,190,55,12}; pl[3]=(Rect){215,165,55,12}; pl[4]=(Rect){125,120,55,12}; pl[5]=(Rect){225,85,55,12}; pl[6]=(Rect){315,60,75,12};
        *nE = 3; e[0]=(Enemy){320,196,26,24,310,370,1.0f,true}; e[1]=(Enemy){215,141,26,24,215,244,0.8f,true}; e[2]=(Enemy){225,61,26,24,225,254,-0.8f,true}; *g=(Rect){355,38,18,18};
    } else if (l == 5) {
        *nP = 6; pl[0]=(Rect){0,220,110,20}; pl[1]=(Rect){145,180,30,40}; pl[2]=(Rect){220,145,30,75}; pl[3]=(Rect){295,110,30,110}; pl[4]=(Rect){170,85,60,12}; pl[5]=(Rect){30,60,80,12};
        *nE = 2; e[0]=(Enemy){50,196,26,24,20,84,0.9f,true}; e[1]=(Enemy){175,61,26,24,170,204,0.8f,true}; *g=(Rect){50,38,18,18};
    } else if (l == 6) {
        *nP = 7; pl[0]=(Rect){0,220,75,20}; pl[1]=(Rect){105,195,50,12}; pl[2]=(Rect){195,195,50,12}; pl[3]=(Rect){285,195,50,12}; pl[4]=(Rect){235,140,60,12}; pl[5]=(Rect){135,100,60,12}; pl[6]=(Rect){250,60,120,12};
        *nE = 3; e[0]=(Enemy){110,171,26,24,105,129,0.6f,true}; e[1]=(Enemy){290,171,26,24,285,309,0.6f,true}; e[2]=(Enemy){265,36,26,24,250,340,1.3f,true}; *g=(Rect){340,38,18,18};
    } else if (l == 7) {
        *nP = 8; pl[0]=(Rect){0,220,70,20}; pl[1]=(Rect){100,175,45,12}; pl[2]=(Rect){185,135,45,12}; pl[3]=(Rect){270,175,45,12}; pl[4]=(Rect){335,130,55,12}; pl[5]=(Rect){235,85,55,12}; pl[6]=(Rect){120,65,65,12}; pl[7]=(Rect){15,45,70,12};
        *nE = 3; e[0]=(Enemy){185,111,26,24,185,204,0.5f,true}; e[1]=(Enemy){235,61,26,24,235,264,0.7f,true}; e[2]=(Enemy){125,41,26,24,120,159,-0.8f,true}; *g=(Rect){35,23,18,18};
    } else {
        *nP = 3; pl[0]=(Rect){0,220,400,20}; pl[1]=(Rect){45,155,85,12}; pl[2]=(Rect){270,155,85,12};
        *nE = 0; *g=(Rect){-100,-100,0,0}; *b=(Boss){280,166,64,54,-1.6f,0,5,5,0,90};
    }
}
int main(int argc, char* argv[]) {
    gfxInitDefault(); C3D_Init(C3D_DEFAULT_CMDBUF_SIZE); C2D_Init(C2D_DEFAULT_MAX_OBJECTS); C2D_Prepare(); initAudio();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT), *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    C2D_TextBuf buf = C2D_TextBufNew(512);
    C2D_Text tTi, tPl, tSk, tMn, tWn, tSb, tBs, tL1, tL2, tL3, tL4, tL5, tL6, tL7, tL8;
    C2D_TextParse(&tTi,buf,"PIXELCUBE 3DS"); C2D_TextParse(&tPl,buf,"PLAY"); C2D_TextParse(&tSk,buf,"CHANGE ICON");
    C2D_TextParse(&tMn,buf,"MENU"); C2D_TextParse(&tWn,buf,"YOU DEFEATED THE BOSS!"); C2D_TextParse(&tSb,buf,"Touch screen to return"); C2D_TextParse(&tBs,buf,"KING DOME HP");
    C2D_TextParse(&tL1,buf,"LEVEL 1 / 8"); C2D_TextParse(&tL2,buf,"LEVEL 2 / 8"); C2D_TextParse(&tL3,buf,"LEVEL 3 / 8"); C2D_TextParse(&tL4,buf,"LEVEL 4 / 8");
    C2D_TextParse(&tL5,buf,"LEVEL 5 / 8"); C2D_TextParse(&tL6,buf,"LEVEL 6 / 8"); C2D_TextParse(&tL7,buf,"LEVEL 7 / 8"); C2D_TextParse(&tL8,buf,"LEVEL 8 - FINAL BOSS");
    C2D_TextOptimize(&tTi); C2D_TextOptimize(&tPl); C2D_TextOptimize(&tSk); C2D_TextOptimize(&tMn); C2D_TextOptimize(&tWn); C2D_TextOptimize(&tSb); C2D_TextOptimize(&tBs);
    C2D_TextOptimize(&tL1); C2D_TextOptimize(&tL2); C2D_TextOptimize(&tL3); C2D_TextOptimize(&tL4); C2D_TextOptimize(&tL5); C2D_TextOptimize(&tL6); C2D_TextOptimize(&tL7); C2D_TextOptimize(&tL8);

    u32 cBg=C2D_Color32(235,240,248,255), cBot=C2D_Color32(28,32,46,255), cPl=C2D_Color32(60,70,90,255), cGl=C2D_Color32(255,200,30,255);
    u32 cPlay=C2D_Color32(34,165,95,255), cSkin=C2D_Color32(55,115,210,255), cMenu=C2D_Color32(190,55,65,255), cW=C2D_Color32(255,255,255,255), cD=C2D_Color32(20,24,34,255);
    State st = ST_TITLE; int lvl = 1, skin = 0, fac = 1, fr = 0, nP = 0, nE = 0;
    Player p; Rect pl[MAX_P]; Enemy en[MAX_E]; Rect g; Boss b;
    playBGM(0);

    while (aptMainLoop()) {
        hidScanInput(); u32 kD = hidKeysDown(), kH = hidKeysHeld(); touchPosition tc; hidTouchRead(&tc);
        if (kD & KEY_START) break;
        fr++;
        if (st == ST_TITLE) {
            playBGM(0);
            if ((kD & KEY_TOUCH) && tc.px>=60 && tc.px<=260 && tc.py>=150 && tc.py<=200) { skin = (skin + 1) % 4; playSFX(0); }
            if (((kD & KEY_TOUCH) && tc.px>=60 && tc.px<=260 && tc.py>=80 && tc.py<=135) || (kD & KEY_A)) { lvl=1; loadLvl(lvl,&p,pl,&nP,en,&nE,&g,&b); st=ST_PLAY; playSFX(2); }
        } else if (st == ST_PLAY) {
            playBGM((lvl == 8) ? 2 : 1);
            if ((kD & KEY_TOUCH) && tc.px>=100 && tc.px<=220 && tc.py>=175 && tc.py<=215) { st = ST_TITLE; playSFX(1); }
            p.vx = (kH & KEY_LEFT) ? -2.9f : ((kH & KEY_RIGHT) ? 2.9f : 0.0f);
            if (p.vx != 0) fac = (p.vx > 0) ? 1 : -1;
            if ((kD & (KEY_A | KEY_B)) && p.onGround) { p.vy = -7.2f; p.onGround = false; playSFX(0); }

            p.x = fmaxf(0.0f, fminf(p.x + p.vx, TOP_W - p.w));
            for (int i = 0; i < nP; i++) {
                if (hit(p.x, p.y, p.w, p.h, pl[i].x, pl[i].y, pl[i].w, pl[i].h)) {
                    if (p.vx > 0) p.x = pl[i].x - p.w;
                    else if (p.vx < 0) p.x = pl[i].x + pl[i].w;
                }
            }

            p.vy = fminf(p.vy + 0.32f, 8.0f); p.y += p.vy; p.onGround = false;
            for (int i = 0; i < nP; i++) {
                if (hit(p.x, p.y, p.w, p.h, pl[i].x, pl[i].y, pl[i].w, pl[i].h)) {
                    if (p.vy > 0) { p.y = pl[i].y - p.h; p.vy = 0; p.onGround = true; }
                    else if (p.vy < 0) { p.y = pl[i].y + pl[i].h; p.vy = 0; }
                }
            }

            if (p.y > TOP_H + 10) { playSFX(1); loadLvl(lvl, &p, pl, &nP, en, &nE, &g, &b); }
            for (int i = 0; i < nE; i++) {
                if (!en[i].alive) continue;
                en[i].x += en[i].speed; if (en[i].x < en[i].minX || en[i].x > en[i].maxX) en[i].speed *= -1;
                if (hit(p.x+2,p.y+2,p.w-4,p.h-4,en[i].x+2,en[i].y+2,en[i].w-4,en[i].h-4)) {
                    if (p.vy > 0 && (p.y+p.h-p.vy) <= en[i].y+10) { en[i].alive = false; p.vy = -5.5f; playSFX(1); }
                    else { playSFX(1); loadLvl(lvl, &p, pl, &nP, en, &nE, &g, &b); }
                }
            }
            if (lvl == 8 && b.hp > 0) {
                if (b.invuln > 0) b.invuln--;
                b.x += b.vx; if (b.x<10) { b.x=10; b.vx=fabsf(b.vx); } if (b.x+b.w>TOP_W-10) { b.x=TOP_W-10-b.w; b.vx=-fabsf(b.vx); }
                if (--b.jumpT <= 0 && b.y >= 165.0f) { b.vy = -6.5f; b.jumpT = 100 + b.hp * 15; }
                b.vy += 0.28f; b.y += b.vy; if (b.y >= 166.0f) { b.y = 166.0f; b.vy = 0; }
                if (hit(p.x+2,p.y+2,p.w-4,p.h-4,b.x+4,b.y+4,b.w-8,b.h-4)) {
                    if (p.vy > 0 && (p.y+p.h-p.vy) <= b.y+18) { p.vy = -6.8f; if (b.invuln == 0) { b.hp--; b.invuln = 45; b.vx *= 1.15f; playSFX(1); if (b.hp <= 0) { st = ST_WIN; playSFX(2); } } }
                    else if (b.invuln == 0) { playSFX(1); loadLvl(8, &p, pl, &nP, en, &nE, &g, &b); }
                }
            }
            if (lvl < 8 && hit(p.x,p.y,p.w,p.h,g.x,g.y,g.w,g.h)) { lvl++; playSFX(2); loadLvl(lvl, &p, pl, &nP, en, &nE, &g, &b); }
        } else if (st == ST_WIN) {
            playBGM(0);
            if ((kD & KEY_TOUCH) || (kD & KEY_A)) st = ST_TITLE;
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, (lvl == 8 && st == ST_PLAY) ? C2D_Color32(45, 30, 52, 255) : cBg); C2D_SceneBegin(top);
        if (st == ST_TITLE) { C2D_DrawRectSolid(0,210,0,TOP_W,30,cPl); drawHero(188,186-fabsf(sinf(fr*0.08f))*18,1,skin); drawEnemy(70,186,fr); drawEnemy(300,186,fr+10); C2D_DrawText(&tTi,C2D_WithColor|C2D_AlignCenter,200,45,0.5f,1.1f,1.1f,cD); }
        else if (st == ST_PLAY) {
            for (int i=0; i<nP; i++) C2D_DrawRectSolid(pl[i].x,pl[i].y,0,pl[i].w,pl[i].h,cPl);
            if (lvl < 8) C2D_DrawRectSolid(g.x,g.y,0,g.w,g.h,cGl);
            for (int i=0; i<nE; i++) if (en[i].alive) drawEnemy(en[i].x,en[i].y,fr);
            if (lvl == 8 && b.hp > 0) { drawBoss(&b,fr); C2D_DrawRectSolid(118,12,0,164,16,C2D_Color32(15,15,22,255)); C2D_DrawRectSolid(120,14,0,(160.0f*b.hp)/b.maxHp,12,C2D_Color32(235,50,60,255)); C2D_DrawText(&tBs,C2D_WithColor|C2D_AlignCenter,200,30,0.5f,0.45f,0.45f,cW); }
            drawHero(p.x, p.y, fac, skin);
        } else { C2D_DrawRectSolid(0,210,0,TOP_W,30,cPl); drawHero(188,186-fabsf(sinf(fr*0.12f))*25,1,skin); C2D_DrawText(&tWn,C2D_WithColor|C2D_AlignCenter,200,65,0.5f,0.85f,0.85f,cPlay); }

        C2D_TargetClear(bot, cBot); C2D_SceneBegin(bot);
        if (st == ST_TITLE) {
            C2D_DrawRectSolid(144,22,0,32,32,C2D_Color32(255,255,255,40)); drawHero(148,26,1,skin);
            C2D_DrawRectSolid(60,80,0,200,55,cPlay); C2D_DrawText(&tPl,C2D_WithColor|C2D_AlignCenter,160,94,0.5f,0.9f,0.9f,cW);
            C2D_DrawRectSolid(60,150,0,200,50,cSkin); C2D_DrawText(&tSk,C2D_WithColor|C2D_AlignCenter,160,164,0.5f,0.7f,0.7f,cW);
        } else if (st == ST_PLAY) {
            C2D_Text* cur = (lvl==1)?&tL1:(lvl==2)?&tL2:(lvl==3)?&tL3:(lvl==4)?&tL4:(lvl==5)?&tL5:(lvl==6)?&tL6:(lvl==7)?&tL7:&tL8;
            C2D_DrawText(cur,C2D_WithColor|C2D_AlignCenter,160,65,0.5f,0.85f,0.85f,cW);
            C2D_DrawRectSolid(100,175,0,120,40,cMenu); C2D_DrawText(&tMn,C2D_WithColor|C2D_AlignCenter,160,185,0.5f,0.65f,0.65f,cW);
        } else {
            C2D_DrawText(&tSb,C2D_WithColor|C2D_AlignCenter,160,105,0.5f,0.7f,0.7f,cW);
        }
        C3D_FrameEnd(0);
    }
    if (audioReady) { ndspExit(); linearFree(bgmData); linearFree(sfxData); }
    C2D_TextBufDelete(buf); C2D_Fini(); C3D_Fini(); gfxExit();
    return 0;
}
