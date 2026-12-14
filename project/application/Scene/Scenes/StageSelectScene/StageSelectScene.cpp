#include "StageSelectScene.h"

#include "Model/ModelManager.h"
#include "Object3d/Object3dCommon.h"
#include "SceneManager.h"
#include "Sprite/SpriteCommon.h"
#include "Light/CommonLight/PointCommonLight.h"
#include <array>
#include <cmath>

StageSelectScene::StageSelectScene() {
	tutorialStageGate_ = std::make_unique<StageSelectGate>();
	stage1Gate_ = std::make_unique<StageSelectGate>();
	player_ = std::make_unique<Player>();
	cameraController_ = std::make_unique<CameraController>();
	skyBox_ = std::make_unique<SkyBox>();
	field_ = std::make_unique<Field>();
}

void StageSelectScene::Finalize() { Object3dCommon::GetInstance()->SetPointLights(nullptr, 0); }

void StageSelectScene::Initialize() {
	ModelManager::GetInstance()->LoadModel("Resources/3d/Rasen/Select/gate", "gate");

	cameraController_->Initialize();

	tutorialStageGate_->SetStageName("Tutorial");
	tutorialStageGate_->Initialize();
	stage1Gate_->SetStageName("Stage1");
	stage1Gate_->Initialize();

	player_->Initialize(cameraController_->GetCamera());

// ゲートの座標
	const Vector3 tutorialGatePosition = {-5.0f, 3.6f, 5.0f};
	const Vector3 stage1GatePosition = {5.0f, 3.6f, 5.0f};

	tutorialStageGate_->SetPosition(tutorialGatePosition);
	stage1Gate_->SetPosition(stage1GatePosition);

	// ゲート用のポイントライト
	std::array<PointCommonLight, 2> gateLights{};

	const std::array<Vector3, 2> gatePositions = {tutorialGatePosition, stage1GatePosition};

	for (size_t i = 0; i < gateLights.size(); ++i) {
		auto& light = gateLights[i];

		// 紫色
		light.color = {0.65f, 0.15f, 1.0f, 1.0f};

		// ゲートの少し手前
		light.position = {gatePositions[i].x, gatePositions[i].y, gatePositions[i].z - 0.5f};

		light.intensity = 3.0f;
		light.radius = 8.0f;
		light.decay = 1.5f;
	}

	Object3dCommon::GetInstance()->SetPointLights(gateLights.data(), static_cast<uint32_t>(gateLights.size()));

	tutorialStageGate_->SetCamera(cameraController_->GetCamera());
	field_->Initialize(cameraController_->GetCamera());
	stage1Gate_->SetCamera(cameraController_->GetCamera());

	skyBox_->Initialize();
	skyBox_->SetDDSTexture("Resources/SkyBox/quantum_deepsea_skybox.dds");
	skyBox_->SetCamera(cameraController_->GetCamera());

	menuUI_.Initialize();
	attackUI_.Initialize();

	selectedStage_ = StageNames::NONE;
}

void StageSelectScene::Update() {
	// フェード中などにシーン切り替えを重複要求しない。
	if (selectedStage_ != StageNames::NONE) {
		return;
	}

	player_->SetCamera(cameraController_->GetCamera());
	tutorialStageGate_->SetCamera(cameraController_->GetCamera());
	stage1Gate_->SetCamera(cameraController_->GetCamera());
	skyBox_->SetCamera(cameraController_->GetCamera());
	field_->SetCamera(cameraController_->GetCamera());

	player_->Update();

	menuUI_.Update();
	attackUI_.SetCurrentAttribute(player_->GetCurrentAttribute());
	attackUI_.SetSpecialCooldownRemaining(player_->GetSpecialAttackCooldownRemaining());
	attackUI_.Update();

	tutorialStageGate_->Update();
	stage1Gate_->Update();
	skyBox_->Update();
	field_->Update();

	Transform cameraPlayerTransform = {
	    player_->GetScale(),
	    player_->GetRotate(),
	    player_->GetPosition(),
	};
	cameraController_->SetPlayerTransform(cameraPlayerTransform);
	cameraController_->Update();

	const Vector3 playerPosition = player_->GetPosition();
	const Vector3 playerScale = player_->GetScale();

	// プレイヤーモデルに合わせた当たり判定の半サイズ。
	const Vector3 playerHalfSize = {
	    0.5f * std::abs(playerScale.x),
	    1.0f * std::abs(playerScale.y),
	    0.5f * std::abs(playerScale.z),
	};
	const AABB playerAABB = RigidBody::MakeAABB(playerPosition, playerHalfSize);

	if (tutorialStageGate_->IsTouchingPlayer(playerAABB)) {
		selectedStage_ = StageNames::TUTORIAL_STAGE;
		SceneManager::GetInstance()->ChangeScene("Tutorial");
		return;
	}

	if (stage1Gate_->IsTouchingPlayer(playerAABB)) {
		selectedStage_ = StageNames::STAGE1;
		SceneManager::GetInstance()->ChangeScene("Game");
		return;
	}
}

void StageSelectScene::Draw() {
	Object3dCommon::GetInstance()->DrawCommon(Object3dCommon::DrawCommonType::Skybox);
	skyBox_->Draw();

	Object3dCommon::GetInstance()->DrawCommon();
	player_->Draw(false);
	tutorialStageGate_->Draw();
	stage1Gate_->Draw();
	field_->Draw();

	Object3dCommon::GetInstance()->DrawCommon(Object3dCommon::DrawCommonType::SkinningOutline);
	player_->Draw(true);
	Object3dCommon::GetInstance()->EndOutlineDraw();

	SpriteCommon::GetInstance()->DrawCommon();
	menuUI_.Draw();
	attackUI_.Draw();
}