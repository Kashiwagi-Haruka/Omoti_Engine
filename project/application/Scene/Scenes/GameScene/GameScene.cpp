#define NOMINMAX
#include "GameScene.h"
#include "AudioManager/BGMManager/BGMManager.h"
#include "CameraController/CameraController.h"
#include "Engine/Editor/EditorManager/EditorManager.h"
#include "GameTimer/GameTimer.h"
#include "GameData/GameData.h"
#include "Object/Background/Sky.h"
#include "Object/Boss/Boss.h"
#include "Object/Characters/Enemy/EnemyManager.h"
#include "Object/Heal/Heal.h"
#include "Object/Load/GameLoad.h"
#include "Object/Player/Player.h"
#include "Object/SpecialGaugeBall/SpecialGaugeBallManager.h"
#include "Object3d/Object3dCommon.h"
#include "OpenWorld/OpenWorld.h"
#include "ParticleManager.h"
#include "PlayCommand/PlayCommand.h"
#include "Rasen/Rasen.h"
#include "SceneManager.h"
#include "Sprite/SpriteCommon.h"
#include "Option/GameSettings.h"
#include <numbers>
#include <algorithm>
#include <cmath>

namespace {
constexpr float kAttackCameraLockOnRange = 10.0f;
constexpr float kLockOnFrontDotThreshold = 0.0f;
constexpr uint32_t kRemoteCameraWidth = 512;
constexpr uint32_t kRemoteCameraHeight = 288;
const Transform kRemoteCameraTransform = {
    {1.0f,  1.0f,  1.0f},
    {0.35f, -2.0f, 0.0f},
    {6.0f,  10.0f, 3.0f},
};
const Transform kRemoteCameraScreenTransform = {
    {8.0f,  4.5f, 1.0f},
    {0.0f,  0.0f, 0.0f},
    {-8.0f, 4.5f, 8.0f},
};

BaseEnemy* TryFindNearestAliveEnemy(Player& player, EnemyManager& enemyManager, float maxDistance) {
	const Vector3 playerPos = player.GetPosition();
	const float playerYaw = player.GetRotate().y;
	const Vector3 playerForward = {std::sinf(playerYaw), 0.0f, std::cosf(playerYaw)};
	BaseEnemy* nearestEnemy = nullptr;
	float nearestDistanceSq = 0.0f;
	const float maxDistanceSq = maxDistance * maxDistance;

	for (const auto& enemy : enemyManager.GetEnemies()) {
		if (!enemy || !enemy->GetIsAlive() || enemy->IsDying() || enemy->GetHP() <= 0) {
			continue;
		}

		Vector3 toEnemy = enemy->GetPosition() - playerPos;
		toEnemy.y = 0.0f;
		const float distanceSq = Function::LengthSquared(toEnemy);
		if (distanceSq > maxDistanceSq) {
			continue;
		}
		if (Function::Dot(playerForward, toEnemy) <= kLockOnFrontDotThreshold) {
			continue;
		}
		if (!nearestEnemy || distanceSq < nearestDistanceSq) {
			nearestEnemy = enemy.get();
			nearestDistanceSq = distanceSq;
		}
	}

	return nearestEnemy;
}

void ApplyLockOnMarker(EnemyManager& enemyManager, BaseEnemy* lockOnEnemy) {
	for (const auto& enemy : enemyManager.GetEnemies()) {
		if (enemy) {
			enemy->SetLockOn(enemy.get() == lockOnEnemy && enemy->GetIsAlive() && !enemy->IsDying() && enemy->GetHP() > 0);
		}
	}
}

bool ContainsLockOnEnemy(EnemyManager& enemyManager, BaseEnemy* lockOnEnemy) {
	if (!lockOnEnemy) {
		return false;
	}
	for (const auto& enemy : enemyManager.GetEnemies()) {
		if (enemy.get() == lockOnEnemy) {
			return enemy->GetIsAlive() && !enemy->IsDying() && enemy->GetHP() > 0;
		}
	}
	return false;
}
} // namespace

GameScene::GameScene() {
	cameraController = std::make_unique<CameraController>();
	skyDome = std::make_unique<Sky>();
	player = std::make_unique<Player>();
	boss_ = std::make_unique<Boss>();
	rasen_ = std::make_unique<Rasen>();
	openWorld_ = std::make_unique<OpenWorld>();
	specialGaugeBallManager_ = std::make_unique<SpecialGaugeBallManager>();
	heal_ = std::make_unique<Heal>();
	field = std::make_unique<Field>();
	sceneTransition = std::make_unique<SceneTransition>();
	uimanager = std::make_unique<UIManager>();

	GameTimer::GetInstance()->Reset();
	Input::GetInstance()->SetIsCursorStability(true);
	Input::GetInstance()->SetIsCursorVisible(false);
	menuManager_ = std::make_unique<MenuManager>();
	team_ = std::make_unique<Team>();
}

GameScene::~GameScene() {}

void GameScene::Finalize() {
	GameData::GetInstance().Save();
	menuManager_->Close();
	rasen_->Finalize();
	openWorld_->Finalize();
	ParticleManager::GetInstance()->Clear();
	ResetPostEffects();
}

void GameScene::Initialize() {
	sceneEndClear = false;
	sceneEndOver = false;
	cameraController->Initialize();

	Object3dCommon::GetInstance()->SetDefaultCamera(cameraController->GetCamera());

	skyDome->Initialize(cameraController->GetCamera());
	player->Initialize(cameraController->GetCamera());
	specialGaugeBallManager_->Initialize(cameraController->GetCamera());
	heal_->Initialize();
	wasSizukuImaginarySpecialAttacking_ = false;

	field->Initialize(cameraController->GetCamera());
	sceneTransition->Initialize(false);
	isSceneChangeRequested_ = false;
	isTransitionIn = true;
	isTransitionOut = false;
	isGameOverPending_ = false;
	gameOverDelayTimer_ = 0.0f;
	nextSceneName.clear();
	GameData::GetInstance().Initialize();
	team_->Initialize();
	player->SetTeam(team_.get());
	uimanager->SetTeam(team_.get());
	uimanager->SetPlayer(player.get());
	uimanager->Initialize();
	uimanager->SetPlayerHPMax(team_->GetActiveCharacterHPMax());
	uimanager->SetPlayerHP(team_->GetActiveCharacterHP());
	uimanager->SetPlayerDashGauge(player->GetDashGauge(), player->GetDashGaugeMax(), player->GetIsDashUIView());
	uimanager->SetSpecialAttackCooldown(player->GetSpecialAttackCooldownRemaining());
	uimanager->SetSkillAttackCooldown(player->GetSkillAttackCooldownRemaining());
	rasen_->Initialize(cameraController->GetCamera());
	openWorld_->Initialize(cameraController->GetCamera());
	playAreaMode_ = PlayAreaMode::kSpiral;

	remoteCamera_ = std::make_unique<RemoteCamera>();
	remoteCamera_->Initialize(kRemoteCameraWidth, kRemoteCameraHeight, cameraController->GetCamera());
	remoteCamera_->SetCameraTransform(kRemoteCameraTransform);
	remoteCamera_->SetScreenTransform(kRemoteCameraScreenTransform);

	lightManager_.Initialize();

	menuManager_->Initialize(*team_);
	menuManager_->SetCharacter(player->GetCharacterObject3d(), player->GetCurrentAttribute());
	menuManager_->Close();

	postEffects_.Initialize();

	normalAttackTargetEnemy_ = nullptr;
	lockOnMarkerEnemy_ = nullptr;
	lockOnMarkerTimer_ = 0.0f;
}

void GameScene::DebugImGui() {
#ifdef USE_IMGUI
	postEffects_.DebugImGui();
	lightManager_.DebugImGui();

	if (ImGui::Begin("Play Area")) {
		ImGui::Text("Play Area: %s", playAreaMode_ == PlayAreaMode::kSpiral ? "Spiral" : "OpenWorld");
		ImGui::Text("Press TAB to switch area mode");
	}
	ImGui::End();

	rasen_->DebugImGui(boss_.get(), cameraController->GetCamera());
#endif
}
void GameScene::ResetPostEffects() {
	// 必殺技が保存していた画面設定を復元してから、既定値に戻す。
	if (auto* special = player->GetSpecial()) {
		special->End();
	}
	if (postEffects_.IsCharacterDissolving()) {
		postEffects_.RestoreCharacterAppearance(player->GetCharacterObject3d());
	}
	postEffects_.Finalize();
}

void GameScene::UpdateSceneTransition() {
	if (!isTransitionIn && !isTransitionOut) {
		return;
	}

	sceneTransition->Update();
	if (!sceneTransition->IsEnd()) {
		return;
	}

	isTransitionIn = false;
	if (isTransitionOut) {
		isSceneChangeRequested_ = true;
		ResetPostEffects();
		SceneManager::GetInstance()->ChangeScene(nextSceneName);
	}
}

void GameScene::UpdateCharacterDeath(float deltaTime) {
	if (!postEffects_.UpdateCharacterDissolve(player->GetCharacterObject3d(), deltaTime)) {
		return;
	}

	if (team_->SwitchToNextAliveMember()) {
		player->SetCharacterType(team_->GetActiveCharacterName());
		postEffects_.RestoreCharacterAppearance(player->GetCharacterObject3d());
		menuManager_->SetCharacter(player->GetCharacterObject3d(), player->GetCurrentAttribute());
	}
}
void GameScene::Update() {
	if (isSceneChangeRequested_) {
		return;
	}

	GameTimer::GetInstance()->Update();
	const float deltaTime = GameBase::GetInstance()->GetDeltaTime();
	postEffects_.UpdateIntro(deltaTime);

	const bool isAltPressed = Input::GetInstance()->PushKey(DIK_LMENU) || Input::GetInstance()->PushKey(DIK_RMENU);
	if (isAltPressed) {
		Input::GetInstance()->SetIsCursorStability(false);
		Input::GetInstance()->SetIsCursorVisible(true);
	} else {
		Input::GetInstance()->SetIsCursorStability(true);
		Input::GetInstance()->SetIsCursorVisible(false);
	}

	BGMManager::GetInstance()->Play(BGMManager::BGMType::Game);
	if (!isTransitionIn && !isTransitionOut && Input::GetInstance()->TriggerKey(DIK_TAB)) {
		playAreaMode_ = (playAreaMode_ == PlayAreaMode::kSpiral) ? PlayAreaMode::kOpenWorld : PlayAreaMode::kSpiral;
		menuManager_->Close();
	}

	if ((playAreaMode_ != PlayAreaMode::kSpiral || !rasen_->IsLevelSelecting()) && !isTransitionIn && !isTransitionOut) {
		menuManager_->Update();
	}

	DebugImGui();
	if (!postEffects_.IsCharacterDissolving() && !player->IsSpecialAttacking()) {
		team_->Update();
	}
	if (team_->ConsumeCharacterSwitchTriggered()) {
		player->SetCharacterType(team_->GetActiveCharacterName());
		menuManager_->SetCharacter(player->GetCharacterObject3d(), player->GetCurrentAttribute());
	}

	if (menuManager_->IsTitleBack()) {
		if (!isTransitionOut) {
			nextSceneName = "Title";
			sceneTransition->Initialize(true);
			isTransitionOut = true;
			menuManager_->Close();
		}
		UpdateSceneTransition();
		return;
	}

	if (menuManager_->IsActive()) {
		postEffects_.SetDashing(false);
		return;
	}
	uimanager->AttributeUIUpdate();
	if (uimanager->GetIsAttributeMenuOpen()) {
		GameBase::GetInstance()->SetTimeScale(0.1f);
	} else {
		GameBase::GetInstance()->SetTimeScale(1.0f);
	}
	UpdateCharacterDeath(deltaTime);
	lightManager_.Update(*player);

	skyDome->SetCamera(cameraController->GetCamera());
	player->SetCamera(cameraController->GetCamera());
	field->SetCamera(cameraController->GetCamera());

	ParticleManager::GetInstance()->Update();
	skyDome->Update();
	field->Update();

	if (playAreaMode_ == PlayAreaMode::kSpiral && PlayCommand::GetInstance()->GetNORMAL_ATTACK_TRIGGER() && !cameraController->IsLockOnCameraActive()) {
		EnemyManager* enemyManager = rasen_->GetEnemyManager();
		if (BaseEnemy* nearestEnemy = TryFindNearestAliveEnemy(*player, *enemyManager, kAttackCameraLockOnRange)) {
			normalAttackTargetEnemy_ = nearestEnemy;
			player->SetAttackApproachTarget(nearestEnemy->GetPosition());
			cameraController->SetNormalAttackTarget(nearestEnemy->GetPosition());
		} else {
			normalAttackTargetEnemy_ = nullptr;
		}
	}

	player->Update();
	const bool isSizukuImaginarySpecialAttacking = player->IsSizuku() && player->GetCurrentAttribute() == Attribute::Imaginary && player->GetIsSpecialAttack();
	if (isSizukuImaginarySpecialAttacking && !wasSizukuImaginarySpecialAttacking_ && team_->HealTeamBySizukuImaginarySpecial()) {
		heal_->Start();
	}
	wasSizukuImaginarySpecialAttacking_ = isSizukuImaginarySpecialAttacking;
	heal_->Update(player->GetPosition(), deltaTime);

	if (playAreaMode_ == PlayAreaMode::kSpiral && player->GetIsAlive()) {
		for (auto& ball : specialGaugeBallManager_->SpecialGaugeBalls()) {
			if (ball) {
				if (ball->TryAutoCollect(player->GetPosition())) {
					team_->AddActiveMemberSpecialGauge(5.0f);
				}
			}
		}
	}
	specialGaugeBallManager_->Update(cameraController->GetCamera(), player->GetMovementLimitCenter(), player->GetMovementLimitRadius());

	postEffects_.SetDashing(player->IsDashing());

	if (playAreaMode_ == PlayAreaMode::kSpiral) {
		rasen_->Update(cameraController->GetCamera(), player.get(), boss_.get());
		EnemyManager* enemyManager = rasen_->GetEnemyManager();
		if (enemyManager != nullptr && enemyManager->GetAliveEnemyCount() == 0 && enemyManager->IsWaveComplete()) {
			cameraController->ClearAttackCameraTarget();
			player->ClearLockOnTarget();
			normalAttackTargetEnemy_ = nullptr;
			ApplyLockOnMarker(*enemyManager, nullptr);
			lockOnMarkerEnemy_ = nullptr;
			lockOnMarkerTimer_ = 0.0f;
		}
		if (rasen_->IsLevelSelecting()) {
			return;
		}

		if (rasen_->IsGoalActive() && player->GetIsAlive() && !isTransitionOut) {
			nextSceneName = "Result";
			sceneTransition->Initialize(true);
			isTransitionOut = true;
		}
	} else {
		openWorld_->Update(cameraController->GetCamera(), player.get());
	}

	if (playAreaMode_ == PlayAreaMode::kSpiral) {
		const bool isGameOver = team_->GetAreAllMembersDead() || rasen_->GetHouse()->GetHP() == 0;
		if (isGameOver && !isTransitionOut) {
			if (!isGameOverPending_) {
				isGameOverPending_ = true;
				gameOverDelayTimer_ = 0.0f;
			}
			gameOverDelayTimer_ += deltaTime;
			if (gameOverDelayTimer_ >= kGameOverDelaySeconds_) {
				nextSceneName = "GameOver";
				sceneTransition->Initialize(true);
				isTransitionOut = true;
			}
		}

		// プレイヤーと敵の当たり判定
		Boss* activeBoss = (rasen_->IsBossActive() && boss_->GetIsAlive()) ? boss_.get() : nullptr;
		Vector3 hitEnemyPos{};
		bool didPlayerAttackHitEnemy = false;
		BaseEnemy* normalAttackHitEnemy = nullptr;
		const bool didNormalAttackHitEnemy = collisionManager_.HandleGameSceneCollisions(
		    *player, *rasen_->GetEnemyManager(), *rasen_->GetHouse(), activeBoss, specialGaugeBallManager_.get(), &hitEnemyPos, &didPlayerAttackHitEnemy, &normalAttackHitEnemy);

		if (didPlayerAttackHitEnemy) {
			postEffects_.StartHitVignette();
		}

		BaseEnemy* playerLockOnTarget = player->GetLockOnTarget();
		if (playerLockOnTarget && !ContainsLockOnEnemy(*rasen_->GetEnemyManager(), playerLockOnTarget)) {
			player->ClearLockOnTarget();
			playerLockOnTarget = nullptr;
		}
		const bool shouldSetLockOnTarget = didNormalAttackHitEnemy && normalAttackHitEnemy && (normalAttackHitEnemy != lockOnMarkerEnemy_ || !cameraController->IsLockOnCameraActive());
		if (shouldSetLockOnTarget) {
			// プレイヤーとカメラは、命中した同一の敵をロックオン対象として共有する。
			lockOnMarkerEnemy_ = normalAttackHitEnemy;
			player->SetLockOnTarget(lockOnMarkerEnemy_);
			cameraController->SetLockOnTarget(lockOnMarkerEnemy_->GetPosition(), kLockOnMarkerDuration_);
			lockOnMarkerTimer_ = kLockOnMarkerDuration_;
		}

		if (player->ConsumeDamageTrigger()) {
			team_->DamageActiveCharacter(player->ConsumePendingDamage());
			cameraController->StartShake(0.75f);

			const bool survived = team_->GetIsActiveCharacterAlive();
			postEffects_.OnPlayerDamaged(survived);
			if (!survived && !team_->GetAreAllMembersDead()) {
				postEffects_.StartCharacterDissolve(player->GetCharacterObject3d());
			}
		}
	}

	postEffects_.UpdateCombatEffects(deltaTime);

	if (playAreaMode_ == PlayAreaMode::kSpiral && rasen_ && rasen_->GetEnemyManager()) {
		EnemyManager& enemyManager = *rasen_->GetEnemyManager();
		if (lockOnMarkerTimer_ > 0.0f) {
			lockOnMarkerTimer_ = std::max(0.0f, lockOnMarkerTimer_ - deltaTime);
		}
		if (normalAttackTargetEnemy_ && !ContainsLockOnEnemy(enemyManager, normalAttackTargetEnemy_)) {
			normalAttackTargetEnemy_ = nullptr;
		}
		if (lockOnMarkerEnemy_ && lockOnMarkerTimer_ > 0.0f && ContainsLockOnEnemy(enemyManager, lockOnMarkerEnemy_)) {
			cameraController->UpdateLockOnTargetPosition(lockOnMarkerEnemy_->GetPosition());
		}
		if (lockOnMarkerEnemy_ && (lockOnMarkerTimer_ <= 0.0f || !ContainsLockOnEnemy(enemyManager, lockOnMarkerEnemy_))) {
			if (player->GetLockOnTarget() == lockOnMarkerEnemy_) {
				player->ClearLockOnTarget();
			}
			lockOnMarkerEnemy_ = nullptr;
			lockOnMarkerTimer_ = 0.0f;
			cameraController->ClearAttackCameraTarget();
		}
		ApplyLockOnMarker(enemyManager, lockOnMarkerEnemy_);
	}

	uimanager->SetPlayerParameters(player->GetParameters());
	uimanager->SetPlayerHPMax(team_->GetActiveCharacterHPMax());
	uimanager->SetPlayerHP(team_->GetActiveCharacterHP());
	uimanager->SetPlayerDashGauge(player->GetDashGauge(), player->GetDashGaugeMax(), player->GetIsDashUIView());
	uimanager->SetSpecialAttackCooldown(player->GetSpecialAttackCooldownRemaining());
	uimanager->SetSkillAttackCooldown(player->GetSkillAttackCooldownRemaining());
	uimanager->Update();

	Transform cameraPlayerTransform = {player->GetScale(), player->GetRotate(), player->GetPosition()};
	cameraController->SetPlayerTransform(cameraPlayerTransform);
	cameraController->SetSizukuSpecialCameraActive(player->IsSizuku() && player->GetIsSpecialAttack(), player->GetCurrentAttribute());
	if (playAreaMode_ == PlayAreaMode::kSpiral && rasen_ && rasen_->GetHouse() && Input::GetInstance()->TriggerButton(Input::PadButton::kButtonDown)) {
		cameraController->LookAtFromPlayerPosition(rasen_->GetHouse()->GetPosition());
	}
	cameraController->Update();

if (GameSettings::showRemoteCamera && remoteCamera_) {

		Transform transform = kRemoteCameraTransform;

		switch (GameSettings::remoteCameraAngle) {

		case GameSettings::RemoteCameraAngle::Default:
			// 現在のカメラ設定を維持
			break;

		case GameSettings::RemoteCameraAngle::TopDown: {

			Vector3 playerPos = player->GetPosition();

			transform.translate = {playerPos.x, playerPos.y + 25.0f, playerPos.z};

			transform.rotate = {std::numbers::pi_v<float> * 0.5f, 0.0f, 0.0f};

			break;
		}
		}

		remoteCamera_->SetCameraTransform(transform);
		remoteCamera_->Update();
	}

	UpdateSceneTransition();
}

void GameScene::DrawRemoteCameraScene(Camera* camera) {
	if (!camera) {
		return;
	}
	skyDome->SetCamera(camera);
	skyDome->Update();
	field->SetCamera(camera);
	field->Update();

	skyDome->Draw();
	field->Draw();

	player->SetCamera(camera);
	player->Draw(false);
	if (playAreaMode_ == PlayAreaMode::kSpiral) {
		remoteCamera_->RestoreRenderTarget();
		rasen_->SetCamera(camera);
		rasen_->DrawRemoteCameraScene();
	}
}

void GameScene::Draw() {
	if (menuManager_ && menuManager_->IsActive()) {
		menuManager_->Draw();
		if (isTransitionIn || isTransitionOut) {
			sceneTransition->Draw();
		}
		return;
	}

	if (remoteCamera_ && remoteCamera_->BeginRender()) {
		if (GameSettings::showRemoteCamera && remoteCamera_ && remoteCamera_->BeginRender()) {

			DrawRemoteCameraScene(remoteCamera_->GetCamera());

			remoteCamera_->EndRender();
		}

		Camera* mainCamera = cameraController->GetCamera();
		player->SetCamera(mainCamera);
		if (playAreaMode_ == PlayAreaMode::kSpiral) {
			rasen_->SetCamera(mainCamera);
		}
		skyDome->SetCamera(mainCamera);
		skyDome->Update();
		field->SetCamera(mainCamera);
		field->Update();
	}

	Object3dCommon::GetInstance()->DrawCommon();
	skyDome->Draw();
	Object3dCommon::GetInstance()->DrawCommon();
	field->Draw();

	player->Draw();
	heal_->Draw(cameraController->GetCamera());
	EditorManager::GetInstance()->DrawEditorGridLines();

	if (playAreaMode_ == PlayAreaMode::kSpiral) {
		rasen_->Draw(boss_.get());
		specialGaugeBallManager_->Draw();
		if (rasen_->IsBossActive()) {
			Object3dCommon::GetInstance()->DrawCommon();
		}
	} else {
		openWorld_->Draw();
	}

	if (GameSettings::showRemoteCamera && remoteCamera_) {

		remoteCamera_->Draw();
	}

	SpriteCommon::GetInstance()->DrawCommon();
	postEffects_.Draw();
	uimanager->Draw();
	if (isTransitionIn || isTransitionOut) {
		sceneTransition->Draw();
	}
}