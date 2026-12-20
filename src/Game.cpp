#include "psx_compat.h"
#include "psx_assets.h"
#include "psx_gfx.h"
#include <psxpad.h>

#include "Game.h"
#include "Utils.h"

#include "PlayScene.h"
#include "WorldScene.h"
#include "IntroScene.h"

CGame* CGame::__instance = NULL;
const char* g_psx_pack = NULL;

static const char* pack_for_scene(int scene_id)
{
	switch (scene_id)
	{
	case 0: return "packs/world.pak";
	case 1: return "packs/level1.pak";
	case 2: return "packs/level1.pak";
	case 3: return "packs/level3.pak";
	case 4: return "packs/level3.pak";
	case 5: return "packs/intro.pak";
	default: return "packs/world.pak";
	}
}

void CGame::Init()
{
	screen_width = SCREEN_WIDTH;
	screen_height = SCREEN_HEIGHT;
	memset(keyStates, 0, sizeof(keyStates));
	prevPadMask = 0;
	cam = Camera::GetInstance();
}

/*
	Utility function to wrap the sprite blitter (used by RenderBoundingBox and
	any direct textured-rectangle draw; normal sprites use CSprite::Draw).
*/
void CGame::Draw(float x, float y, LPDIRECT3DTEXTURE9 texture, int left, int top, int right, int bottom, int alpha)
{
	if (!texture || !texture->entry) return;
	const PsxRectEntry* re = psx_tex_find_rect(texture->entry, left, top, right, bottom);
	if (!re) return;
	PsxDrawPiece pcs[4];
	int n = re->npieces;
	if (n > 4) n = 4;
	for (int i = 0; i < n; i++)
	{
		const PsxPieceEntry& pe = re->pieces[i];
		pcs[i].page = pe.page;
		pcs[i].u = pe.px;
		pcs[i].v = pe.py;
		pcs[i].w = pe.w;
		pcs[i].h = pe.h;
		pcs[i].dx = (int16_t)pe.sdx;
		pcs[i].dy = (int16_t)pe.sdy;
		pcs[i].pad = 0;
	}
	D3DXVECTOR3 p = cam->GetPositionInCamera(D3DXVECTOR3(x, y, 0));
	gfx_draw_pieces(p.x, p.y, pcs, n, alpha);
}

int CGame::IsKeyDown(int KeyCode)
{
	return (keyStates[KeyCode] & 0x80) > 0;
}

void CGame::InitKeyboard()
{
	memset(keyStates, 0, sizeof(keyStates));
	prevPadMask = 0;
}

/* Maps the PS1 controller to the virtual keys the original game expects:
 *   D-pad    -> arrow keys
 *   Cross    -> S (jump / confirm / enter level)
 *   Square   -> A (run / hold / attack)
 *   Start    -> Enter (start the intro)
 */
void CGame::ProcessKeyboard()
{
	struct PadMap { uint32_t bit; int key; };
	static const PadMap padMap[] = {
		{ PAD_LEFT,   DIK_LEFT  },
		{ PAD_RIGHT,  DIK_RIGHT },
		{ PAD_UP,     DIK_UP    },
		{ PAD_DOWN,   DIK_DOWN  },
		{ PAD_CROSS,  DIK_S     },
		{ PAD_SQUARE, DIK_A     },
		{ PAD_START,  DIK_RETURN },
	};
	const int nMap = (int)(sizeof(padMap) / sizeof(padMap[0]));

	uint32_t pad = gfx_pad_state();
	uint32_t changed = pad ^ prevPadMask;

	for (int i = 0; i < nMap; i++)
	{
		if (pad & padMap[i].bit) keyStates[padMap[i].key] |= 0x80;
		else keyStates[padMap[i].key] &= ~0x80;
	}

	if (keyHandler) keyHandler->KeyState((BYTE*)&keyStates);

	if (keyHandler)
	{
		for (int i = 0; i < nMap; i++)
		{
			if (changed & padMap[i].bit)
			{
				if (pad & padMap[i].bit) keyHandler->OnKeyDown(padMap[i].key);
				else keyHandler->OnKeyUp(padMap[i].key);
			}
		}
	}
	prevPadMask = pad;
}

CGame::~CGame()
{
}

/*
	Standard sweptAABB implementation
	Source: GameDev.net
*/
void CGame::SweptAABB(
	float ml, float mt, float mr, float mb,
	float dx, float dy,
	float sl, float st, float sr, float sb,
	float& t, float& nx, float& ny)
{
	float dx_entry, dx_exit, tx_entry, tx_exit;
	float dy_entry, dy_exit, ty_entry, ty_exit;

	float t_entry;
	float t_exit;

	t = -1.0f;			// no collision
	nx = ny = 0;

	//
	// Broad-phase test
	//

	float bl = dx > 0 ? ml : ml + dx;
	float bt = dy > 0 ? mt : mt + dy;
	float br = dx > 0 ? mr + dx : mr;
	float bb = dy > 0 ? mb + dy : mb;

	if (br < sl || bl > sr || bb < st || bt > sb) return;

	if (dx == 0 && dy == 0) return;		// moving object is not moving > obvious no collision

	if (dx > 0)
	{
		dx_entry = sl - mr;
		dx_exit = sr - ml;
	}
	else if (dx < 0)
	{
		dx_entry = sr - ml;
		dx_exit = sl - mr;
	}

	if (dy > 0)
	{
		dy_entry = st - mb;
		dy_exit = sb - mt;
	}
	else if (dy < 0)
	{
		dy_entry = sb - mt;
		dy_exit = st - mb;
	}

	if (dx == 0)
	{
		tx_entry = -999999.0f;
		tx_exit = 999999.0f;
	}
	else
	{
		tx_entry = dx_entry / dx;
		tx_exit = dx_exit / dx;
	}

	if (dy == 0)
	{
		ty_entry = -99999.0f;
		ty_exit = 99999.0f;
	}
	else
	{
		ty_entry = dy_entry / dy;
		ty_exit = dy_exit / dy;
	}

	if ((tx_entry < 0.0f && ty_entry < 0.0f) || tx_entry > 1.0f || ty_entry > 1.0f) return;

	t_entry = max(tx_entry, ty_entry);
	t_exit = min(tx_exit, ty_exit);

	if (t_entry > t_exit) return;

	t = t_entry;

	if (tx_entry > ty_entry)
	{
		ny = 0.0f;
		dx > 0 ? nx = -1.0f : nx = 1.0f;
	}
	else
	{
		nx = 0.0f;
		dy > 0 ? ny = -1.0f : ny = 1.0f;
	}
}

CGame* CGame::GetInstance()
{
	if (__instance == NULL) __instance = new CGame();
	return __instance;
}

#define MAX_GAME_LINE 1024

#define GAME_FILE_SECTION_UNKNOWN -1
#define GAME_FILE_SECTION_SETTINGS 1
#define GAME_FILE_SECTION_SCENES 2

void CGame::_ParseSection_SETTINGS(string line)
{
	vector<string> tokens = split(line);

	if (tokens.size() < 2) return;
	if (tokens[0] == "start")
		current_scene = atoi(tokens[1].c_str());
	else
		DebugOut("[ERROR] Unknown game setting %s\n", ToWSTR(tokens[0]).c_str());
}

void CGame::_ParseSection_SCENES(string line)
{
	vector<string> tokens = split(line);

	if (tokens.size() < 2) return;
	int id = atoi(tokens[0].c_str());
	LPCWSTR path = ToLPCWSTR(tokens[1]);
	int type = atoi(tokens[2].c_str());
	bool isCameraAutoMove = atoi(tokens[3].c_str());
	if (type == PLAYSCENE)
	{
		LPSCENE playscene = new CPlayScene(id, path);
		playscene->SetCamerAutoMove(isCameraAutoMove);
		scenes[id] = playscene;
	}
	if (type == WORLDSCENE)
	{
		LPSCENE worldscene = new CWorldScene(id, path);
		scenes[id] = worldscene;
	}
	if (type == INTROSCENE)
	{
		LPSCENE introscene = new CIntroScene(id, path);
		scenes[id] = introscene;
	}
}

/*
	Load game campaign file and load/initiate first scene
*/
void CGame::Load(LPCWSTR gameFile)
{
	ifstream f;
	f.open(gameFile);
	char str[MAX_GAME_LINE];

	// current resource section flag
	int section = GAME_FILE_SECTION_UNKNOWN;

	while (f.getline(str, MAX_GAME_LINE))
	{
		string line(str);

		if (line[0] == '#') continue;	// skip comment lines

		if (line == "[SETTINGS]") { section = GAME_FILE_SECTION_SETTINGS; continue; }
		if (line == "[SCENES]") { section = GAME_FILE_SECTION_SCENES; continue; }

		//
		// data section
		//
		switch (section)
		{
		case GAME_FILE_SECTION_SETTINGS: _ParseSection_SETTINGS(line); break;
		case GAME_FILE_SECTION_SCENES: _ParseSection_SCENES(line); break;
		}
	}
	f.close();
	SwitchScene(current_scene);
}

void CGame::SwitchScene(int scene_id)
{
	if (dynamic_cast<CPlayScene*>(scenes[current_scene]))
		((CPlayScene*)scenes[current_scene])->BackUpPlayer();
	scenes[current_scene]->Unload();

	CTextures::GetInstance()->Clear();
	CSprites::GetInstance()->Clear();
	CAnimations::GetInstance()->Clear();
	CAnimationSets::GetInstance()->Clear();

	current_scene = scene_id;
	g_psx_pack = pack_for_scene(scene_id);
	LPSCENE s = scenes[scene_id];
	if (s == NULL) return;
	CGame::GetInstance()->SetKeyHandler(s->GetKeyEventHandler());
	s->Load();
	if (dynamic_cast<CPlayScene*>(scenes[current_scene]))
		((CPlayScene*)scenes[current_scene])->LoadBackUp();
}

void CGame::SwitchBackScene(int scene_id, float start_x, float start_y) {
	pre_scene = current_scene;
	current_scene = scene_id;
	LPSCENE s = scenes[scene_id];
	CGame::GetInstance()->SetKeyHandler(s->GetKeyEventHandler());

	CMario* omario = ((CPlayScene*)scenes[pre_scene])->GetPlayer();
	omario->SetPosition(start_x, start_y);
	((CPlayScene*)s)->SetPlayer(omario);
	((CPlayScene*)s)->GetPlayer()->wannaTele = false;
	((CPlayScene*)s)->GetPlayer()->pipeUpTimer.Start();
}

void CGame::SwitchExtraScene(int scene_id, float start_x, float start_y, bool pipeUp)
{
	bool isHaveToReload = true;
	if (pre_scene == scene_id)
		isHaveToReload = false;

	//switch scene
	pre_scene = current_scene;
	current_scene = scene_id;
	LPSCENE s = scenes[scene_id];
	CGame::GetInstance()->SetKeyHandler(s->GetKeyEventHandler());

	//put player to extrascene
	CMario* omario = ((CPlayScene*)scenes[pre_scene])->GetPlayer();
	omario->SetPosition(start_x, start_y);
	((CPlayScene*)s)->SetPlayer(omario);

	//load extra scene if necessary
	if (isHaveToReload)
		s->Load();

	if (pipeUp)
	{
		((CPlayScene*)s)->GetPlayer()->wannaTele = false;
		((CPlayScene*)s)->GetPlayer()->pipeUpTimer.Start();
	}
	else
	{
		((CPlayScene*)s)->GetPlayer()->wannaTele = false;
		((CPlayScene*)s)->GetPlayer()->pipeDownTimer.Start();
	}
}
