#include "Sprites.h"
#include "psx_compat.h"
#include "psx_assets.h"
#include "Camera.h"
#include "psx_gfx.h"

CSprite::CSprite(int id, int left, int top, int right, int bottom, LPDIRECT3DTEXTURE9 tex)
{
	this->id = id;
	npieces = 0;
	extra = NULL;

	if (!tex || !tex->entry) return;

	PsxDrawPiece tmp[4];
	int n = 0;

	if (tex->is_tileset && (right - left) == 16 && (bottom - top) == 16 && left >= 0 && top >= 0)
	{
		int cols = tex->tile_cols;
		int col = left / 16;
		int row = top / 16;
		int nidx = row * cols + col;
		if (nidx >= 0 && nidx < tex->tile_total)
		{
			const uint16_t* tmap = (const uint16_t*)((const uint8_t*)tex->entry + sizeof(PsxTexEntry) + (uint32_t)tex->entry->nrects * sizeof(PsxRectEntry));
			unsigned ri = tmap[nidx];
			if (ri < tex->entry->nrects)
			{
				const PsxRectEntry* re = &tex->rects[ri];
				n = re->npieces;
				if (n > 4) n = 4;
				for (int i = 0; i < n; i++)
				{
					const PsxPieceEntry& pe = re->pieces[i];
					tmp[i].page = pe.page;
					tmp[i].u = pe.px;
					tmp[i].v = pe.py;
					tmp[i].w = pe.w;
					tmp[i].h = pe.h;
					tmp[i].dx = (int16_t)pe.sdx;
					tmp[i].dy = (int16_t)pe.sdy;
					tmp[i].pad = 0;
				}
			}
		}
	}

	if (n == 0)
	{
		const PsxRectEntry* re = psx_tex_find_rect(tex->entry, left, top, right, bottom);
		if (re)
		{
			n = re->npieces;
			if (n > 4) n = 4;
			for (int i = 0; i < n; i++)
			{
				const PsxPieceEntry& pe = re->pieces[i];
				tmp[i].page = pe.page;
				tmp[i].u = pe.px;
				tmp[i].v = pe.py;
				tmp[i].w = pe.w;
				tmp[i].h = pe.h;
				tmp[i].dx = (int16_t)pe.sdx;
				tmp[i].dy = (int16_t)pe.sdy;
				tmp[i].pad = 0;
			}
		}
	}

	npieces = (uint8_t)n;
	if (n == 1)
	{
		p0 = tmp[0];
	}
	else if (n > 1)
	{
		extra = new PsxDrawPiece[n];
		for (int i = 0; i < n; i++) extra[i] = tmp[i];
	}
}

CSprite::~CSprite()
{
	if (extra) { delete[] extra; extra = NULL; }
}

void CSprite::Draw(float x, float y, int alpha)
{
	if (!npieces) return;
	D3DXVECTOR3 cp = Camera::GetInstance()->GetCameraPosition();
	const PsxDrawPiece* pcs = (npieces == 1) ? &p0 : extra;
	gfx_draw_pieces_i((int)x - (int)cp.x, (int)y - (int)cp.y, pcs, (int)npieces, alpha);
}

void CSprite::DrawI(int sx, int sy, int alpha)
{
	if (!npieces) return;
	const PsxDrawPiece* pcs = (npieces == 1) ? &p0 : extra;
	gfx_draw_pieces_i(sx, sy, pcs, (int)npieces, alpha);
}

CSprites * CSprites::__instance = NULL;

CSprites *CSprites::GetInstance()
{
	if (__instance == NULL) __instance = new CSprites();
	return __instance;
}

void CSprites::Add(int id, int left, int top, int right, int bottom, LPDIRECT3DTEXTURE9 tex)
{
	LPSPRITE s = new CSprite(id, left, top, right, bottom, tex);
	sprites[id] = s;
}

LPSPRITE CSprites::Get(int id)
{
	return sprites[id];
}

/*
	Clear all loaded sprites
*/
void CSprites::Clear()
{
	/* NB: the map is a vector of entries; delete then drop the whole table. */
	for (unsigned i = 0; i < sprites.size(); i++)
	{
		LPSPRITE s = sprites.begin()[i].second;
		if (s) delete s;
	}
	sprites.clear();
}
