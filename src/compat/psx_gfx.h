#pragma once
#include <stdint.h>

/* A drawable piece of a sprite, in packed 4bpp texture-page space.
 * dx/dy are offsets in source (game) pixels from the sprite origin. */
struct PsxDrawPiece {
    uint8_t page, u, v, pad;
    uint16_t w, h;
    int16_t dx, dy;
} __attribute__((packed));

void gfx_init();
void gfx_frame_end();
void gfx_draw_pieces(float x, float y, const PsxDrawPiece* pieces, int n, int alpha);
void gfx_draw_pieces_i(int ix, int iy, const PsxDrawPiece* pieces, int n, int alpha);

uint32_t gfx_frames();
uint32_t gfx_pad_state();

