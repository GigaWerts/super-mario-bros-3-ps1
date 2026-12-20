#include "psx_compat.h"
#include "psx_gfx.h"
#include "psx_assets.h"
#include "Game.h"
#include "Scene.h"

CGame* game;

void Update(DWORD dt)
{
	CGame::GetInstance()->GetCurrentScene()->Update(dt);
}

void Render()
{
	CGame::GetInstance()->GetCurrentScene()->Render();
}

int main(int argc, const char** argv)
{
	(void)argc; (void)argv;

	gfx_init();
	assets_init();

	game = CGame::GetInstance();
	game->Init();
	game->InitKeyboard();

	game->Load("Resources/Scene/mario-sample.txt");

	uint32_t last_ms = psx_millis();
	for (;;)
	{
		game->ProcessKeyboard();
		uint32_t now = psx_millis();
		uint32_t dt = now - last_ms;
		last_ms = now;
		if (dt > 100) dt = 100;

		Update(dt);
		Render();
		gfx_frame_end();
	}
	return 0;
}
