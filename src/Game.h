#pragma once

#include "psx_compat.h"
#include "Camera.h"
#include "Scene.h"

using namespace std;

#define KEYBOARD_BUFFER_SIZE 1024

class CGame
{
	static CGame* __instance;

	BYTE  keyStates[256];			// Virtual key states (populated from the PS1 pad)
	uint32_t prevPadMask;
	LPKEYEVENTHANDLER keyHandler = NULL;

	Camera* cam;

	int screen_width;
	int screen_height;

	unordered_map<int, LPSCENE> scenes;
	int current_scene = 0;
	int pre_scene = -1;

	void _ParseSection_SETTINGS(string line);
	void _ParseSection_SCENES(string line);

public:
	void InitKeyboard();
	void SetKeyHandler(LPKEYEVENTHANDLER handler) { keyHandler = handler; }
	void Init();
	void Draw(float x, float y, LPDIRECT3DTEXTURE9 texture, int left, int top, int right, int bottom, int alpha = 255);

	int IsKeyDown(int KeyCode);
	void ProcessKeyboard();

	void Load(LPCWSTR gameFile);
	LPSCENE GetCurrentScene() { return scenes[current_scene]; }
	void SwitchScene(int scene_id);
	void SwitchBackScene(int scene_id, float start_x = 0, float start_y = 0);
	void SwitchExtraScene(int scene_id, float start_x = 0, float start_y = 0, bool pipeUp = false);

	int GetScreenWidth() { return screen_width; }
	int GetScreenHeight() { return screen_height; }

	static void SweptAABB(
		float ml,			// move left
		float mt,			// move top
		float mr,			// move right
		float mb,			// move bottom
		float dx,			//
		float dy,			//
		float sl,			// static left
		float st,
		float sr,
		float sb,
		float& t,
		float& nx,
		float& ny);

	static CGame* GetInstance();

	~CGame();
};
