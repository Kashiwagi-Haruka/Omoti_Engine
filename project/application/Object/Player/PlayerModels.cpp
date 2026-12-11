#include "PlayerModels.h"
#include "Function.h"
#include "GameBase.h"
#include "Model/ModelManager.h"
#include "Object3d/Object3dCommon.h"
#include <algorithm>
#include "imgui.h"
#include <cmath>
#include <numbers>

PlayerModels::PlayerModels() : state_(PlayableAnimationType::Idle) {};
PlayerModels::~PlayerModels() {};

void PlayerModels::SetCharacterType(const std::string& characterName) {
	if (!playableManager_.ChangePlayable(characterName)) {
		playableManager_.ChangePlayable("Sizuku");
	}
	currentCharacter_ = playableManager_.GetCurrentPlayable();
}

void PlayerModels::Initialize() {
	playableManager_.Initialize();
	currentCharacter_ = playableManager_.GetCurrentPlayable();
	animationDefinitions_ = {
	    {"Idle",        PlayableAnimationType::Idle,        true },
	    {"Walk",        PlayableAnimationType::Walk,        true },
	    {"Attack1",     PlayableAnimationType::Attack1,     false},
	    {"Attack2",     PlayableAnimationType::Attack2,     false},
	    {"Attack3",     PlayableAnimationType::Attack3,     false},
	    {"Attack4",     PlayableAnimationType::Attack4,     false},
	    {"FallAttack",  PlayableAnimationType::FallAttack,  false},
	    {"SkillAttack", PlayableAnimationType::SkillAttack, false},
	    {"damage",      PlayableAnimationType::Damage,      true },
	    {"InitIdle",    PlayableAnimationType::InitIdle,    true }
    };

}

void PlayerModels::Update() {
	if (!currentCharacter_) {
		return;
	}

	currentCharacter_->SetTransform(player_);
	std::string animationName = "Idle";

	auto animationFinder = std::find_if(animationDefinitions_.begin(), animationDefinitions_.end(), [this](const PlayableAnimationDefinition& def) { return def.type == state_; });
	if (animationFinder != animationDefinitions_.end()) {
		animationName = animationFinder->name;
	}

	currentCharacter_->SetAnimation(animationName);
	currentCharacter_->SetCamera(camera_);
	currentCharacter_->Update();

#ifdef USE_IMGUI
	if (!ImGui::Begin("Player Parts Adjust")) {
		ImGui::End();
		return;
	}

	if (ImGui::CollapsingHeader("Player Root")) {
		ImGui::DragFloat3("Player Pos", &player_.translate.x, 0.01f);
		ImGui::DragFloat3("Player Rot", &player_.rotate.x, 0.01f);
		ImGui::DragFloat3("Player Scale", &player_.scale.x, 0.01f);
	}

	ImGui::End();
#endif
}

void PlayerModels::Draw(bool drawOutline) {
	if (!currentCharacter_) {
		return;
	}
	Object3dCommon::GetInstance()->DrawCommon(Object3dCommon::DrawCommonType::SkinningToon);
	currentCharacter_->Draw();
	if (!drawOutline) {
		return;
	}
	Object3dCommon::GetInstance()->DrawCommon(Object3dCommon::DrawCommonType::SkinningToonOutline);
	currentCharacter_->Draw();
	Object3dCommon::GetInstance()->EndOutlineDraw();
}
std::optional<Matrix4x4> PlayerModels::GetJointWorldMatrix(const std::string& jointName) const {
	if (!currentCharacter_) {
		return std::nullopt;
	}
	return currentCharacter_->GetJointWorldMatrix(jointName);
}


bool PlayerModels::IsAttackAnimationFinished() const { return currentCharacter_ ? currentCharacter_->IsAnimationFinished() : false; }

Object3d* PlayerModels::GetCharacterObject3d() { return currentCharacter_ ? currentCharacter_->GetObject3d() : nullptr; }

Attribute PlayerModels::GetCurrentAttribute() const { return currentCharacter_ ? currentCharacter_->GetAttribute() : Attribute::None; }

void PlayerModels::SetCurrentAttribute(Attribute attribute) {
	if (currentCharacter_) {
		currentCharacter_->SetAttribute(attribute);
	}
}
const BaseParameter& PlayerModels::GetCurrentBaseParameter() const {
	static const BaseParameter emptyBase{};
	return currentCharacter_ ? currentCharacter_->GetBaseParameter() : emptyBase;
}

const Parameter& PlayerModels::GetCurrentParameter() const {
	static const Parameter emptyParameter{};
	return currentCharacter_ ? currentCharacter_->GetParameter() : emptyParameter;
}