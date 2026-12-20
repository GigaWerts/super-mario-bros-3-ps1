#pragma once
#include "psx_compat.h"
#include "psx_assets.h"

using namespace std;

/*
	Manage texture database (PS1 texture packs)
*/
class CTextures
{
	static CTextures * __instance;

	unordered_map<int, LPDIRECT3DTEXTURE9> textures;
	PsxTexture pool[20];
	int npool;

public:
	CTextures();
	void Add(int id, LPCWSTR filePath, D3DCOLOR transparentColor);
	LPDIRECT3DTEXTURE9 Get(unsigned int id);

	void Clear();
	static CTextures * GetInstance();
};
