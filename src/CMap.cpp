#include "CMap.h"
#include "Utils.h"
#include "Define.h"
#include "Camera.h"
#include "Textures.h"
#include "Game.h"

CMap::CMap(int TileSetID, int TotalRowsOfMap, int TotalColumnsOfMap, int TotalRowsOfTileSet, int  TotalColumnsOfTileSet, int TotalTiles)
{
	TileSet = CTextures::GetInstance()->Get(TileSetID);
	this->TotalRowsOfMap = TotalRowsOfMap;
	this->TotalColumnsOfMap = TotalColumnsOfMap;
	this->TotalRowsOfTileSet = TotalRowsOfTileSet;
	this->TotalColumnsOfTileSet = TotalColumnsOfTileSet;
	this->TotalTiles = TotalTiles;
	TileMap = NULL;
	//DebugOut("CMap contructor");
}

CMap::~CMap()
{
	for (size_t i = 0; i < Tiles.size(); i++)
		delete Tiles[i];
	Tiles.clear();
	if (TileMap != NULL)
	{
		for (int i = 0; i < TotalRowsOfMap; i++)
			delete[] TileMap[i];
		delete[] TileMap;
		TileMap = NULL;
	}
}

void CMap::Render()
{
	Camera* cam = Camera::GetInstance();
	D3DXVECTOR3 cp = cam->GetCameraPosition();
	int camx = (int)cp.x;
	int camy = (int)cp.y;
	int FirstColumn = camx / TILE_WIDTH;
	if (FirstColumn < 0) FirstColumn = 0;
	int LastColumn = (camx + SCREEN_WIDTH + TILE_WIDTH - 1) / TILE_WIDTH;
	if (LastColumn >= TotalColumnsOfMap) LastColumn = TotalColumnsOfMap - 1;
	int FirstRow = (camy + HUD_HEIGHT - TILE_HEIGHT) / TILE_HEIGHT;
	if (FirstRow < 0) FirstRow = 0;
	int LastRow = (camy + HUD_HEIGHT + SCREEN_HEIGHT) / TILE_HEIGHT;
	if (LastRow > TotalRowsOfMap) LastRow = TotalRowsOfMap;
	int baseY = -HUD_HEIGHT - camy;
	for (int r = FirstRow; r < LastRow; r++)
	{
		int sy = r * TILE_HEIGHT + baseY;
		int* row = TileMap[r];
		for (int c = FirstColumn; c <= LastColumn; c++)
		{
			int index = row[c] - 1;
			if (index >= 0 && index < TotalTiles)
				Tiles.at(index)->DrawI(c * TILE_WIDTH - camx, sy);
		}
	}
}

void CMap::SetTileMapData(int** TileMapData)
{
	TileMap = TileMapData;
	//DebugOut("CMap SetTileMapData");

}


void CMap::ExtractTileFromTileSet()
{
	for (int TileNum = 0; TileNum < TotalTiles; TileNum++)
	{
		int left = TileNum % TotalColumnsOfTileSet * TILE_WIDTH;
		int top = TileNum / TotalColumnsOfTileSet * TILE_HEIGHT;
		int right = left + TILE_WIDTH;
		int bottom = top + TILE_HEIGHT;
		//DebugOut("[DETAILS]	left %d top %d right %d bottom %d\n", left, top, right, bottom);
		LPSPRITE NewTile = new CSprite(TileNum, left, top, right, bottom, TileSet); // get tile from tileset
		this->Tiles.push_back(NewTile);
	}
	//DebugOut("CMap ExtractTileFromTileSet");

}

int CMap::GetMapWidth()
{
	//DebugOut("CMap GetMapWidth");

	return TotalColumnsOfMap * TILE_WIDTH;
}

int CMap::GetMapHeight()
{
	//DebugOut("CMap GetMapHeight");

	return TotalRowsOfMap * TILE_HEIGHT;
}