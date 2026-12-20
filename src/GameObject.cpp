#include "psx_compat.h"
#include "psx_compat.h"


#include "Utils.h"
#include "Textures.h"
#include "Game.h"
#include "GameObject.h"
#include "Sprites.h"

CGameObject::CGameObject()
{
	psxType = PT_GAMEOBJECT;
	dt = 0;
	x = y = 0;
	vx = vy = 0;
	nx = 1;
	dx = vx * dt;
	dy = vy * dt;
	ax = ay = 0;
	state = 0;
	animation_set = nullptr;
}

void CGameObject::Update(DWORD dt, vector<LPGAMEOBJECT>* coObjects)
{
	this->dt = dt;
	dx = vx * dt;
	dy = vy * dt;
}

/*
	Extension of original SweptAABB to deal with two moving objects
*/
LPCOLLISIONEVENT CGameObject::SweptAABBEx(LPGAMEOBJECT coO)
{
	float sl, st, sr, sb;		// static object bbox
	float ml, mt, mr, mb;		// moving object bbox
	float t, nx, ny;

	coO->GetBoundingBox(sl, st, sr, sb);

	// deal with moving object: m speed = original m speed - collide object speed
	float svx, svy;
	coO->GetSpeed(svx, svy);

	float sdx = svx * dt;
	float sdy = svy * dt;

	// (rdx, rdy) is RELATIVE movement distance/velocity 
	float rdx = this->dx - sdx;
	float rdy = this->dy - sdy;

	GetBoundingBox(ml, mt, mr, mb);

	CGame::SweptAABB(
		ml, mt, mr, mb,
		rdx, rdy,
		sl, st, sr, sb,
		t, nx, ny
	);

	CCollisionEvent* e = new CCollisionEvent(t, nx, ny, rdx, rdy, coO);
	return e;
}

/*
	Calculate potential collisions with the list of colliable objects

	coObjects: the list of colliable objects
	coEvents: list of potential collisions
*/
/* Fixed pool for collision events: avoids thousands of new/delete per frame. */
static const int PSX_COLL_POOL = 512;
static unsigned char psx_coll_pool[PSX_COLL_POOL * sizeof(CCollisionEvent)] __attribute__((aligned(8)));
static int psx_coll_free[PSX_COLL_POOL];
static int psx_coll_free_top = -1;
static int psx_coll_bump = 0;

void* CCollisionEvent::operator new(size_t sz)
{
	(void)sz;
	if (psx_coll_free_top >= 0) { int i = psx_coll_free[psx_coll_free_top--]; return &psx_coll_pool[(size_t)i * sizeof(CCollisionEvent)]; }
	if (psx_coll_bump < PSX_COLL_POOL) { int i = psx_coll_bump++; return &psx_coll_pool[(size_t)i * sizeof(CCollisionEvent)]; }
	return malloc(sizeof(CCollisionEvent));
}
void CCollisionEvent::operator delete(void* p)
{
	if (!p) return;
	unsigned char* b = (unsigned char*)psx_coll_pool;
	unsigned char* q = (unsigned char*)p;
	if (q >= b && q < b + sizeof(psx_coll_pool)) {
		int i = (int)((q - b) / sizeof(CCollisionEvent));
		psx_coll_free[++psx_coll_free_top] = i;
		return;
	}
	free(p);
}

void CGameObject::CalcPotentialCollisions(
	vector<LPGAMEOBJECT>* coObjects,
	vector<LPCOLLISIONEVENT>& coEvents)
{
	int mx = (int)x, my = (int)y;
	UINT n = coObjects->size();
	for (UINT i = 0; i < n; i++)
	{
		LPGAMEOBJECT coO = coObjects->at(i);
		int ox = (int)coO->x, oy = (int)coO->y;
		if (ox > mx + 140 || ox < mx - 140 || oy > my + 140 || oy < my - 140) continue;
		LPCOLLISIONEVENT e = SweptAABBEx(coO);
		if (e->t > 0 && e->t <= 1.0f)
			coEvents.push_back(e);
		else
			delete e;
	}
	std::sort(coEvents.begin(), coEvents.end(), CCollisionEvent::compare);
}

void CGameObject::FilterCollision(
	vector<LPCOLLISIONEVENT>& coEvents,
	vector<LPCOLLISIONEVENT>& coEventsResult,
	float& min_tx, float& min_ty,
	float& nx, float& ny, float& rdx, float& rdy)
{
	min_tx = 1.0f;
	min_ty = 1.0f;
	int min_ix = -1;
	int min_iy = -1;

	nx = 0.0f;
	ny = 0.0f;

	coEventsResult.clear();

	for (UINT i = 0; i < coEvents.size(); i++)
	{
		LPCOLLISIONEVENT c = coEvents[i];

		if (c->nx != 0 && (min_ix < 0 || c->t < min_tx)) {
			min_tx = c->t; nx = c->nx; min_ix = i; rdx = c->dx;
		}

		if (c->ny != 0 && (min_iy < 0 || c->t < min_ty)) {
			min_ty = c->t; ny = c->ny; min_iy = i; rdy = c->dy;
		}
	}

	if (min_ix >= 0) coEventsResult.push_back(coEvents[min_ix]);
	if (min_iy >= 0) coEventsResult.push_back(coEvents[min_iy]);
}


void CGameObject::RenderBoundingBox(int alpha)
{
	D3DXVECTOR3 p(x, y, 0);
	WINRECT rect;

	LPDIRECT3DTEXTURE9 bbox = CTextures::GetInstance()->Get(ID_TEX_BBOX);

	float l, t, r, b;

	this->GetBoundingBox(l, t, r, b);
	rect.left = 0;
	rect.top = 0;
	rect.right = (int)r - (int)l;
	rect.bottom = (int)b - (int)t;

	CGame::GetInstance()->Draw(x, y - HUD_HEIGHT, bbox, rect.left, rect.top, rect.right, rect.bottom, alpha);
}


CGameObject::~CGameObject()
{

}