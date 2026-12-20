#pragma once
#include "psx_compat.h"
#include "psx_gfx.h"

using namespace std;

class CSprite
{
	int id;				// Sprite ID in the sprite database
	uint8_t npieces;
	uint8_t pad_[3];
	PsxDrawPiece p0;
	PsxDrawPiece* extra;
public:
	CSprite(int id, int left, int top, int right, int bottom, LPDIRECT3DTEXTURE9 tex);
	~CSprite();

	void Draw(float x, float y, int alpha = 255);
	void DrawI(int sx, int sy, int alpha = 255);
};

typedef CSprite * LPSPRITE;

/*
	Manage sprite database
*/
class CSprites
{
	static CSprites * __instance;

public:
	unordered_map<int, LPSPRITE> sprites;
	void Add(int id, int left, int top, int right, int bottom, LPDIRECT3DTEXTURE9 tex);
	LPSPRITE Get(int id);
	void Clear();

	static CSprites * GetInstance();
};
