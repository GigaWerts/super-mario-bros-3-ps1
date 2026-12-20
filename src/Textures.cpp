#include "psx_compat.h"
#include "psx_assets.h"
#include "Utils.h"
#include "Textures.h"

CTextures * CTextures::__instance = NULL;

CTextures::CTextures()
{
	npool = 0;
}

CTextures *CTextures::GetInstance()
{
	if (__instance == NULL) __instance = new CTextures();
	return __instance;
}

void CTextures::Add(int id, LPCWSTR filePath, D3DCOLOR transparentColor)
{
	(void)transparentColor;
	char norm[80];
	psx_normpath(filePath, norm, sizeof(norm));

	if (!psxPackLoaded)
	{
		const char* pack = g_psx_pack;
		if (!pack || !psx_pack_load(pack))
		{
			textures[id] = NULL;
			return;
		}
	}

	const PsxTexEntry* e = psx_pack_find_texture(norm);
	if (!e || npool >= 20)
	{
		textures[id] = NULL;
		return;
	}

	PsxTexture* t = &pool[npool++];
	t->id = id;
	t->entry = e;
	t->rects = (const PsxRectEntry*)((const uint8_t*)e + sizeof(PsxTexEntry));
	t->is_tileset = (e->kind == 1);
	t->tile_cols = e->tile_cols;
	t->tile_total = e->tile_total;
	textures[id] = t;
}

LPDIRECT3DTEXTURE9 CTextures::Get(unsigned int id)
{
	return textures[id];
}

/*
	Clear all loaded textures (and free the VRAM page pool for the next scene)
*/
void CTextures::Clear()
{
	textures.clear();
	npool = 0;
	psxPackLoaded = 0;
}
