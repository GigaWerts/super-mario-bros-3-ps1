#pragma once
/*
 * Windows / Direct3D compatibility shims for the PS1 port.
 */
#include "mini_std.h"
#include <stdint.h>

#ifndef NULL
#define NULL 0
#endif

typedef uint8_t  BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef uint32_t UINT;
typedef uint64_t ULONGLONG;
typedef int32_t  HRESULT;
typedef void*    HWND;
typedef uint32_t D3DCOLOR;
typedef const char* LPCWSTR;

#define D3DCOLOR_XRGB(r, g, b) ((D3DCOLOR)0)
#define ZeroMemory(p, n) memset((p), 0, (n))
#define OutputDebugString(x) ((void)0)
static inline void Sleep(unsigned long) {}

struct WINRECT { int left, top, right, bottom; };

struct D3DXVECTOR3 {
    float x, y, z;
    D3DXVECTOR3() : x(0), y(0), z(0) {}
    D3DXVECTOR3(float a, float b, float c) : x(a), y(b), z(c) {}
};
static inline D3DXVECTOR3 operator+(const D3DXVECTOR3& a, const D3DXVECTOR3& b) { return D3DXVECTOR3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline D3DXVECTOR3 operator-(const D3DXVECTOR3& a, const D3DXVECTOR3& b) { return D3DXVECTOR3(a.x - b.x, a.y - b.y, a.z - b.z); }

/* Virtual key codes used by the original game's input handlers. They are
 * mapped from the PS1 controller in CGame::ProcessKeyboard(). */
enum {
    DIK_LEFT = 1, DIK_RIGHT, DIK_UP, DIK_DOWN, DIK_S, DIK_A,
    DIK_RETURN, DIK_1, DIK_2, DIK_3, DIK_4, DIK_T
};

struct PsxTexture;
typedef PsxTexture* LPDIRECT3DTEXTURE9;

/* Current texture pack name (set by CGame::SwitchScene) */
extern const char* g_psx_pack;

/* Time base (frame-locked millisecond clock) */
uint32_t psx_millis();
static inline ULONGLONG GetTickCount64() { return (ULONGLONG)psx_millis(); }
static inline long time(long* p) { long t = (long)(psx_millis() / 1000); if (p) *p = t; return t; }

/* ------------------------------------------------------------------ */
/* RTTI-free replacement for dynamic_cast                              */
/* ------------------------------------------------------------------ */
struct PsxTyped {
    int psxType;
    PsxTyped() : psxType(0) {}
    int GetPsxType() const { return psxType; }
};

enum PsxTypeIdEnum {
    PT_NONE = 0,
    PT_GAMEOBJECT, PT_BRICK, PT_BREAKABLEBRICK, PT_QUESTIONBRICK, PT_INTROGROUND,
    PT_GOOMBA, PT_KOOPAS, PT_BLOCK, PT_MUSICALBRICK, PT_SWITCH, PT_PLANT,
    PT_FIREPLANT, PT_COIN, PT_LEAF, PT_MUSHROOM, PT_BOOMERANGBROTHER,
    PT_BOOMERANG, PT_FIREBULLET, PT_PLANTBULLET, PT_SCORE, PT_PIECE, PT_CARD,
    PT_TINYGOOMBA, PT_WORLDMAPOBJECT, PT_PORTAL, PT_MARIO, PT_TANOOKI, PT_ABYSS,
    PT_WORLDPLAYER, PT_SCENE, PT_PLAYSCENE, PT_INTROSCENE, PT_WORLDSCENE
};

extern const int psxParentOf[];

class CGameObject; class CScene; class CBrick; class CBreakableBrick;
class CQuestionBrick; class CIntroGround; class CGoomba; class CKoopas;
class CBlock; class CMusicalBrick; class CSwitch; class CPlant; class CFirePlant;
class CCoin; class CLeaf; class CMushroom; class CBoomerangBrother; class CBoomerang;
class CFireBullet; class CPlantBullet; class CScore; class CPiece; class CCard;
class CTinyGoomba; class CWorldMapObject; class CPortal; class CMario; class CTanooki;
class CAbyss; class CWorldPlayer; class CPlayScene; class CIntroScene; class CWorldScene;

template<class T> struct PsxTypeId;
#define PSX_TYPE_DECL(cls, id) template<> struct PsxTypeId<cls> { enum { value = id }; }
PSX_TYPE_DECL(CGameObject, PT_GAMEOBJECT);
PSX_TYPE_DECL(CScene, PT_SCENE);
PSX_TYPE_DECL(CBrick, PT_BRICK);
PSX_TYPE_DECL(CBreakableBrick, PT_BREAKABLEBRICK);
PSX_TYPE_DECL(CQuestionBrick, PT_QUESTIONBRICK);
PSX_TYPE_DECL(CIntroGround, PT_INTROGROUND);
PSX_TYPE_DECL(CGoomba, PT_GOOMBA);
PSX_TYPE_DECL(CKoopas, PT_KOOPAS);
PSX_TYPE_DECL(CBlock, PT_BLOCK);
PSX_TYPE_DECL(CMusicalBrick, PT_MUSICALBRICK);
PSX_TYPE_DECL(CSwitch, PT_SWITCH);
PSX_TYPE_DECL(CPlant, PT_PLANT);
PSX_TYPE_DECL(CFirePlant, PT_FIREPLANT);
PSX_TYPE_DECL(CCoin, PT_COIN);
PSX_TYPE_DECL(CLeaf, PT_LEAF);
PSX_TYPE_DECL(CMushroom, PT_MUSHROOM);
PSX_TYPE_DECL(CBoomerangBrother, PT_BOOMERANGBROTHER);
PSX_TYPE_DECL(CBoomerang, PT_BOOMERANG);
PSX_TYPE_DECL(CFireBullet, PT_FIREBULLET);
PSX_TYPE_DECL(CPlantBullet, PT_PLANTBULLET);
PSX_TYPE_DECL(CScore, PT_SCORE);
PSX_TYPE_DECL(CPiece, PT_PIECE);
PSX_TYPE_DECL(CCard, PT_CARD);
PSX_TYPE_DECL(CTinyGoomba, PT_TINYGOOMBA);
PSX_TYPE_DECL(CWorldMapObject, PT_WORLDMAPOBJECT);
PSX_TYPE_DECL(CPortal, PT_PORTAL);
PSX_TYPE_DECL(CMario, PT_MARIO);
PSX_TYPE_DECL(CTanooki, PT_TANOOKI);
PSX_TYPE_DECL(CAbyss, PT_ABYSS);
PSX_TYPE_DECL(CWorldPlayer, PT_WORLDPLAYER);
PSX_TYPE_DECL(CPlayScene, PT_PLAYSCENE);
PSX_TYPE_DECL(CIntroScene, PT_INTROSCENE);
PSX_TYPE_DECL(CWorldScene, PT_WORLDSCENE);

template<class T> struct PsxStripPtr { typedef T type; };
template<class T> struct PsxStripPtr<T*> { typedef T type; };

/* Note: T is a pointer type, e.g. dynamic_cast<CGoomba*>(p) */
template<class T>
inline T psx_dcast(PsxTyped* p) {
    typedef typename PsxStripPtr<T>::type C;
    int want = PsxTypeId<C>::value;
    for (int t = p ? p->psxType : 0; t; t = psxParentOf[t]) {
        if (t == want) return static_cast<T>(p);
    }
    return (T)0;
}
#define dynamic_cast psx_dcast
