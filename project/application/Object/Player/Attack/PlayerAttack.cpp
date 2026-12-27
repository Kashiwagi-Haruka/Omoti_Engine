#define NOMINMAX
#include "PlayerAttack.h"
#include "Team/Team.h"

#include "AudioManager/SEManager/SEManager.h"
#include "GameBase.h"
#include "PlayCommand/PlayCommand.h"

#include <algorithm>

PlayerAttack::PlayerAttack() {
	sword_ = std::make_unique<PlayerSword>();
	skill_ = std::make_unique<PlayerSkill>();
	special_ = std::make_unique<PlayerSpecialAttack>();
	key_ = std::make_unique<PlayerKey>();
}

PlayerAttack::~PlayerAttack() = default;

void PlayerAttack::SetCamera(Camera* camera) {
	camera_ = camera;
	if (sword_) {
		sword_->SetCamera(camera_);
	}
	if (skill_) {
		skill_->SetCamera(camera_);
	}
	if (special_) {
		special_->SetCamera(camera_);
	}
	if (key_) {
		key_->SetCamera(camera_);
	}
}

void PlayerAttack::Initialize() {
	isAttacking_ = false;
	comboStep_ = 0;
	comboTimer_ = 0.0f;
	comboWindow_ = 0.8f;
	canCombo_ = false;
	nextComboInput_ = false;
	nextHeavyAttackInput_ = false;
	isfalling = false;
	isJump = false;

	attackHoldTimer_ = 0.0f;
	heavyAttackThreshold_ = 0.3f;
	isFallingAttack_ = false;

	isSkillAttack = false;
	isSpecialAttack = false;
	specialAttackCooldowns_.clear();
	skillAttackCooldowns_.clear();

	sword_->Initialize();
	sword_->SetCamera(camera_);
	skill_->Initialize();
	skill_->SetCamera(camera_);
	special_->Initialize();
	special_->SetCamera(camera_);
	key_->Initialize();
	key_->SetCamera(camera_);
}

void PlayerAttack::SetAttackName(std::string /*AttackName*/) {}

void PlayerAttack::Update() {
	normalAttackStartedThisFrame_ = false;
	auto* command = PlayCommand::GetInstance();

	// 段階が変わった後に、前の段階のコンボ予約を発動させない。
	if (!command->AllowsNormalAttack()) {
		nextComboInput_ = false;
		nextHeavyAttackInput_ = false;
		attackHoldTimer_ = 0.0f;
	}

	const float deltaTime = GameBase::GetInstance()->GetDeltaTime();
	for (auto& [name, cooldown] : specialAttackCooldowns_) {
		(void)name;
		cooldown = std::max(0.0f, cooldown - deltaTime);
	}
	for (auto& [name, cooldown] : skillAttackCooldowns_) {
		(void)name;
		cooldown = std::max(0.0f, cooldown - deltaTime);
	}

	if (isFallingAttack_) {
		return;
	}
	if (isSkillAttack) {
		models_->SetStateM(PlayableAnimationType::SkillAttack);
	}
	if (IsSpecialAnimationPlaying()) {
		models_->SetStateM(PlayableAnimationType::Idle);
	}

	if (!isSkillAttack && !IsSpecialAnimationPlaying()) {
		if (comboTimer_ > 0.0f) {
			comboTimer_ -= deltaTime;
			if (comboTimer_ <= 0.0f) {
				comboStep_ = 0;
				canCombo_ = false;
			}
		}

		if (command->GetNORMAL_ATTACK_PUSH()) {
			attackHoldTimer_ += deltaTime;
		}

		if (command->GetNORMAL_ATTACK_TRIGGER() || (canCombo_ && nextComboInput_)) {
			if (isfalling || isJump) {
				isFallingAttack_ = true;
				isAttacking_ = true;
				attackState_ = AttackState::kFallingAttack;
				sword_->StartAttack(5);

				comboStep_ = 0;
				canCombo_ = false;
				comboTimer_ = 0.0f;
				attackHoldTimer_ = 0.0f;
				return;
			}

			if (!isAttacking_) {
				if (nextComboInput_ && canCombo_) {
					nextComboInput_ = false;
				}
				if (!canCombo_) {
					nextComboInput_ = true;
				}

				normalAttackStartedThisFrame_ = true;
				++comboStep_;
				if (comboStep_ > 4) {
					comboStep_ = 1;
				}

				isAttacking_ = true;
				canCombo_ = false;
				comboTimer_ = comboWindow_;

				switch (comboStep_) {
				case 1:
					attackState_ = AttackState::kWeakAttack1;
					sword_->StartAttack(1);
					SEManager::GetInstance()->Play(SEManager::SEType::NormalAttack);
					SEManager::GetInstance()->Play(SEManager::SEType::NormalAttack2);
					models_->SetStateM(PlayableAnimationType::Attack1);
					break;
				case 2:
					attackState_ = AttackState::kWeakAttack2;
					sword_->StartAttack(2);
					SEManager::GetInstance()->Play(SEManager::SEType::NormalAttack);
					SEManager::GetInstance()->Play(SEManager::SEType::NormalAttack2);
					models_->SetStateM(PlayableAnimationType::Attack2);
					break;
				case 3:
					attackState_ = AttackState::kWeakAttack3;
					sword_->StartAttack(3);
					SEManager::GetInstance()->Play(SEManager::SEType::NormalAttack);
					SEManager::GetInstance()->Play(SEManager::SEType::NormalAttack2);
					models_->SetStateM(PlayableAnimationType::Attack3);
					break;
				case 4:
					attackState_ = AttackState::kWeakAttack4;
					sword_->StartAttack(4);
					SEManager::GetInstance()->Play(SEManager::SEType::EndAttack);
					models_->SetStateM(PlayableAnimationType::Attack4);
					break;
				}
			}
		}

		if (command->GetNORMAL_ATTACK_RELEASE()) {
			if (attackHoldTimer_ >= heavyAttackThreshold_ && isAttacking_) {
				attackState_ = AttackState::kStrongAttack;
				sword_->StartAttack(6);
				models_->SetStateM(PlayableAnimationType::Attack4);

				comboStep_ = 0;
				canCombo_ = false;
				comboTimer_ = 0.0f;
			}

			attackHoldTimer_ = 0.0f;
		}

		if (isAttacking_ && !isFallingAttack_ && models_->IsAttackAnimationFinished()) {
			isAttacking_ = false;
			canCombo_ = true;
			sword_->EndAttack();

			if (comboStep_ >= 4) {
				comboStep_ = 0;
				canCombo_ = false;
				comboTimer_ = 0.0f;
			}
			if (attackState_ == AttackState::kStrongAttack) {
				comboStep_ = 0;
				canCombo_ = false;
				comboTimer_ = 0.0f;
			}
		}
	}

	if (command->GetSKILL_ATTACK() && !isSkillAttack && IsSkillAttackReady()) {
		ResetNormalAttackState();
		isSkillAttack = true;
		skillAttackCooldowns_[characterName_] = kSkillAttackCooldownDuration_ * skillCooldownMultiplier_;
		attackState_ = AttackState::kSkillAttack;
		skill_->SetAttribute(models_->GetCurrentAttribute());
		skill_->StartAttack(playerTransform_);
		SEManager::GetInstance()->Play(SEManager::SEType::Magic);

		comboStep_ = 0;
		canCombo_ = false;
		comboTimer_ = 0.0f;
	}

	if (command->GetSPECIAL_ATTACK() && !isSpecialAttack && IsSpecialAttackReady() && team_ && team_->TryConsumeActiveSpecialGauge()) {
		ResetNormalAttackState();
		isSpecialAttack = true;
		specialAttackCooldowns_[characterName_] = kSpecialAttackCooldownDuration_;
		attackState_ = AttackState::kSpecialAttack;
		special_->SetPlayerTransform(playerTransform_);
		if (models_ && characterName_ == "Sizuku") {
			special_->SetAttribute(models_->GetCurrentAttribute());
		}
		special_->Start();
		SEManager::GetInstance()->Play(SEManager::SEType::Magic);

		comboStep_ = 0;
		canCombo_ = false;
		comboTimer_ = 0.0f;
	}

	if (isSkillAttack) {
		key_->StartAnimation();
		skill_->SetCamera(camera_);
		skill_->Update();
		if (skill_->IsSkillEnd()) {
			isSkillAttack = false;
		}
	}

	if (isSpecialAttack) {
		special_->SetCamera(camera_);
		special_->Update();
		if (special_->IsEnd()) {
			isSpecialAttack = false;
		}
	}
}

void PlayerAttack::UpdateAttachments() {
	key_->SetCamera(camera_);
	key_->SetPlayerTransform(playerTransform_);
	key_->Update();

	const auto swordJointMatrix = models_->GetJointWorldMatrix("剣");
	sword_->SetCamera(camera_);
	sword_->SetPlayerYaw(playerTransform_.rotate.y);
	sword_->Update(playerTransform_, swordJointMatrix);
}

void PlayerAttack::ResetNormalAttackState() {
	isAttacking_ = false;
	isFallingAttack_ = false;
	comboStep_ = 0;
	comboTimer_ = 0.0f;
	canCombo_ = false;
	nextComboInput_ = false;
	nextHeavyAttackInput_ = false;
	attackHoldTimer_ = 0.0f;
	sword_->EndAttack();
}

void PlayerAttack::EndAttack() {
	isAttacking_ = false;
	isFallingAttack_ = false;
	isSkillAttack = false;
	isSpecialAttack = false;
	sword_->EndAttack();
}

void PlayerAttack::Draw() {
	if (isSkillAttack) {
		skill_->Draw();
	}
	if (isSpecialAttack) {
		special_->Draw();
	}
	key_->Draw();
	sword_->Draw();
}