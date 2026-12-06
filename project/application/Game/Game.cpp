#include "Game.h"
#include "SceneManager.h"
#include "AudioManager/BGMManager/BGMManager.h"
#include "AudioManager/SEManager/SEManager.h"
#include "Object/Load/GameLoad.h"
#include "PlayCommand/PlayCommand.h"

void Game::Initialize() {
	FrameWork::Initialize();
	GameBase::GetInstance()->Initialize(L"LE3A_04_カシワギハルカ_氷華", 1280, 720);
	GameBase::GetInstance()->SetFPSVisible(false);
	SetUnhandledExceptionFilter(GameBase::GetInstance()->ExportDump);
	GameBase::GetInstance()->SetWindowIconFromFile(L"Resources/2d/GameIcon/GameIcon.ico");
	sceneFactory_ = std::make_unique<SceneFactory>();
	SceneManager::GetInstance()->SetSceneFactory(sceneFactory_.get());
	SceneManager::GetInstance()->ChangeScene("Title");
	/*SceneManager::GetInstance()->ChangeScene("Character");*/
	/*SceneManager::GetInstance()->ChangeScene("Sample");*/
	/*SceneManager::GetInstance()->ChangeScene("Game");*/
	/*SceneManager::GetInstance()->ChangeScene("Result");*/
	/*SceneManager::GetInstance()->ChangeScene("Tutorial");*/
}

void Game::Update() {
	FrameWork::Update();
	GameBase::GetInstance()->BeginFlame();

	SceneManager::GetInstance()->Update();
	if (!GameBase::GetInstance()->ProcessMessage()) {
		endRequest_ = true;
	}
}

void Game::Draw() {
	SceneManager::GetInstance()->Draw();

	// ゲームの処理
	GameBase::GetInstance()->EndFlame();
}

void Game::Finalize() {
	PlayCommand::GetInstance()->Finalize();
	GameLoad::GetInstance()->Finalize();
	SceneManager::GetInstance()->Finalize();
	SEManager::GetInstance()->Finalize();
	BGMManager::GetInstance()->Finalize();
	GameBase::GetInstance()->Finalize();
	d3dResourceLeakChecker.LeakChecker();
	CoUninitialize();
	FrameWork::Finalize();
}