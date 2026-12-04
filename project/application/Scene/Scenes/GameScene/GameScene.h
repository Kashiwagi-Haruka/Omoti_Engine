#pragma once
#include "Audio.h"
#include "BaseScene.h"
#include "CollisionManager/CollisionManager.h"
#include "GameBase.h"
#include "LightManager/LightManager.h"
#include "Menu/MenuManager.h"
#include "Object/Field/Field.h"
#include "Object/RemoteCamera/RemoteCamera.h"
#include "Object3d/Object3d.h"
#include "OpenWorld/OpenWorld.h"
#include "PostEffectManager/GameScene/GameScenePostEffectManager.h"
#include "Rasen/Rasen.h"
#include "SceneTransition/SceneTransition.h"
#include "Sprite.h"
#include "Team/Team.h"
#include "UI/UIManager/UIManager.h"
#include "Vector2.h"
#include <cstdint>
#include <imgui.h>
#include <string>
class Player;
class CameraController;
class Sky;
class Boss;
class BaseEnemy;
class Camera;
class SpecialGaugeBallManager;
class Heal;

class GameScene : public BaseScene {
private:
	bool IsPKey = false;
	bool IsXButton = false;
	bool IsKeyboard = true;
	uint32_t color;

	std::unique_ptr<UIManager> uimanager;
	std::unique_ptr<SceneTransition> sceneTransition;
	std::unique_ptr<Player> player;
	std::unique_ptr<Sky> skyDome;
	std::unique_ptr<CameraController> cameraController;
	std::unique_ptr<Field> field;
	std::unique_ptr<RemoteCamera> remoteCamera_;
	std::unique_ptr<MenuManager> menuManager_;

	CollisionManager collisionManager_;
	GameScenePostEffectManager postEffects_;

	bool isTransitionIn = true;
	bool isTransitionOut = false;
	bool isSceneChangeRequested_ = false;
	std::string nextSceneName;

	std::unique_ptr<Team> team_;

	enum class PlayAreaMode { kSpiral, kOpenWorld };

	std::unique_ptr<Boss> boss_;
	std::unique_ptr<Rasen> rasen_;
	std::unique_ptr<OpenWorld> openWorld_;
	std::unique_ptr<SpecialGaugeBallManager> specialGaugeBallManager_;
	PlayAreaMode playAreaMode_ = PlayAreaMode::kSpiral;
	std::unique_ptr<Heal> heal_;
	bool wasSizukuImaginarySpecialAttacking_ = false;

	LightManager lightManager_;

	bool sceneEndClear = false;
	bool sceneEndOver = false;
	BaseEnemy* lockOnMarkerEnemy_ = nullptr;
	BaseEnemy* normalAttackTargetEnemy_ = nullptr;
	float lockOnMarkerTimer_ = 0.0f;
	static constexpr float kLockOnMarkerDuration_ = 0.5f;
	bool isGameOverPending_ = false;
	float gameOverDelayTimer_ = 0.0f;
	static constexpr float kGameOverDelaySeconds_ = 1.0f;

	void DrawRemoteCameraScene(Camera* camera);
	void UpdateSceneTransition();
	void ResetPostEffects();
	void UpdateCharacterDeath(float deltaTime);

public:
	GameScene();
	~GameScene() override;

	void Initialize() override;
	void Update() override;
	void Draw() override;
	void Finalize() override;

	void DebugImGui();
};