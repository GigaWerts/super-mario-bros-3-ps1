#pragma once
#include <stdint.h>

#define PSX_MAX_PAGES 24

/* Binary layout shared with tools/build_assets.py */
struct PsxPieceEntry {
    uint8_t page, pad, px, py;
    uint16_t w, h, sdx, sdy;
} __attribute__((packed));

struct PsxRectEntry {
    int16_t l, t, r, b;
    uint8_t npieces, pad;
    uint16_t rsv;
    PsxPieceEntry pieces[4];
} __attribute__((packed));

struct PsxTexEntry {
    char name[40];
    uint8_t kind, pad0;
    uint16_t tile_cols, tile_total;
    uint16_t tile_unique, nrects;
    uint16_t pad2;
    uint32_t reserved;
} __attribute__((packed));

/* Runtime handle stored by CTextures (LPDIRECT3DTEXTURE9 points to this) */
struct PsxTexture {
    int id;
    const PsxTexEntry* entry;
    const PsxRectEntry* rects;
    int is_tileset;
    int tile_cols, tile_total;
};

extern uint16_t psxPageTpage[PSX_MAX_PAGES];
extern uint16_t psxPageClut[PSX_MAX_PAGES];
extern int psxPackNPages;
extern int psxPackLoaded;

void assets_init();
bool psx_pack_load(const char* name);
const PsxTexEntry* psx_pack_find_texture(const char* normalized_path);
const PsxRectEntry* psx_tex_find_rect(const PsxTexEntry* e, int l, int t, int r, int b);

/* Normalizes backslashes to forward slashes. */
void psx_normpath(const char* in, char* out, int outsz);

/* Archive access used by std::ifstream and the asset loader. */
void* psx_asset_load(const char* normalized_name, unsigned* out_size);
