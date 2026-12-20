#include "psx_gfx.h"
#include "psx_assets.h"
#include "psx_compat.h"
#include <psxgpu.h>
#include <psxetc.h>
#include <psxapi.h>
#include <psxpad.h>

#define SCREEN_XRES 256
#define SCREEN_YRES 240
#define OT_LEN      800
#define PKT_SIZE    32768

/* game resolution: 272 x 256 -> PS1 framebuffer 256 x 240 */
#define SCALE_X_MUL (16.0f / 17.0f)
#define SCALE_Y_MUL (15.0f / 16.0f)

static DISPENV disp[2];
static DRAWENV draw[2];
static uint32_t ot[2][OT_LEN] __attribute__((aligned(4)));
static uint8_t pktbuf[2][PKT_SIZE] __attribute__((aligned(4)));
static int db = 0;
static uint8_t* pkt;
static int draw_count = 0;
static uint32_t frame_count = 0;
static uint32_t g_ms = 0;
static uint8_t pad_buff[2][34];

static inline int round_i(float v) { return (int)(v + (v >= 0.0f ? 0.5f : -0.5f)); }

void gfx_init() {
    ResetGraph(0);
    SetDefDispEnv(&disp[0], 0, 0, SCREEN_XRES, SCREEN_YRES);
    SetDefDispEnv(&disp[1], 0, SCREEN_YRES, SCREEN_XRES, SCREEN_YRES);
    SetDefDrawEnv(&draw[0], 0, SCREEN_YRES, SCREEN_XRES, SCREEN_YRES);
    SetDefDrawEnv(&draw[1], 0, 0, SCREEN_XRES, SCREEN_YRES);
    for (int i = 0; i < 2; i++) {
        /* BACKGROUND_COLOR D3DCOLOR_XRGB(225,255,255) in 15-bit RGB */
        setRGB0(&draw[i], 225, 255, 255);
        draw[i].isbg = 1;
        draw[i].dtd = 0;
    }
    db = 0;
    pkt = pktbuf[0];
    draw_count = 0;
    frame_count = 0;
    ClearOTagR(ot[0], OT_LEN);
    ClearOTagR(ot[1], OT_LEN);
    PutDispEnv(&disp[0]);
    PutDrawEnv(&draw[0]);
    SetDispMask(1);

    InitPAD(&pad_buff[0][0], 34, &pad_buff[1][0], 34);
    StartPAD();
    ChangeClearPAD(0);
}

uint32_t gfx_frames() { return frame_count; }

uint32_t psx_millis() {
    /* 60 Hz frame-locked clock; updated once per frame in gfx_frame_end() */
    return g_ms;
}

void gfx_frame_end() {
    DrawSync(0);
    VSync(0);
    PutDispEnv(&disp[db]);
    PutDrawEnv(&draw[db]);
    DrawOTag(ot[db] + (OT_LEN - 1));
    db ^= 1;
    ClearOTagR(ot[db], OT_LEN);
    pkt = pktbuf[db];
    draw_count = 0;
    frame_count++;
    g_ms = (uint32_t)(((uint64_t)frame_count * 1000ULL) / 60ULL);
}

uint32_t gfx_pad_state() {
    PADTYPE* pad = (PADTYPE*)pad_buff[0];
    if (pad->stat != 0) return 0;
    if (pad->type != 0x4 && pad->type != 0x5 && pad->type != 0x7) return 0;
    return (uint32_t)((~pad->btn) & 0xFFFF);
}

void gfx_draw_pieces(float x, float y, const PsxDrawPiece* pieces, int n, int alpha) {
    gfx_draw_pieces_i((int)x, (int)y, pieces, n, alpha);
}

void gfx_draw_pieces_i(int ix, int iy, const PsxDrawPiece* pieces, int n, int alpha) {
    int semi = (alpha < 255);
    /* 272x256 game pixels -> 256x240 framebuffer: x*16/17, y*15/16 (integer). */
    for (int i = 0; i < n; i++) {
        if (draw_count >= 760) return;
        const PsxDrawPiece* pc = &pieces[i];
        int gx0 = ix + (int)pc->dx;
        int gy0 = iy + (int)pc->dy;
        int gx1 = gx0 + (int)pc->w;
        int gy1 = gy0 + (int)pc->h;
        int sx0 = (gx0 * 16) / 17;
        int sy0 = (gy0 * 15) >> 4;
        int sx1 = (gx1 * 16) / 17;
        int sy1 = (gy1 * 15) >> 4;
        if (sx1 <= 0 || sy1 <= 0 || sx0 >= SCREEN_XRES || sy0 >= SCREEN_YRES) continue;
        if (sx1 <= sx0) sx1 = sx0 + 1;
        if (sy1 <= sy0) sy1 = sy0 + 1;
        if (sx0 < -1024) sx0 = -1024;
        if (sy0 < -1024) sy0 = -1024;
        if (sx1 > 1280) sx1 = 1280;
        if (sy1 > 1264) sy1 = 1264;
        POLY_FT4* p = (POLY_FT4*)pkt;
        pkt += sizeof(POLY_FT4);
        setPolyFT4(p);
        setSemiTrans(p, semi);
        setRGB0(p, 128, 128, 128);
        p->clut = psxPageClut[pc->page];
        p->tpage = psxPageTpage[pc->page];
        uint8_t u1 = (uint8_t)(pc->u + pc->w);
        uint8_t v1 = (uint8_t)(pc->v + pc->h);
        p->u0 = pc->u; p->v0 = pc->v;
        p->u1 = u1;    p->v1 = pc->v;
        p->u2 = pc->u; p->v2 = v1;
        p->u3 = u1;    p->v3 = v1;
        setXY4(p, sx0, sy0, sx1, sy0, sx0, sy1, sx1, sy1);
        addPrim(&ot[db][OT_LEN - 1 - draw_count], p);
        draw_count++;
    }
}
