#include "Scene.h"

CScene::CScene(int id, LPCWSTR filePath)
{
	psxType = PT_SCENE;
	this->id = id;
	this->sceneFilePath = filePath;
}