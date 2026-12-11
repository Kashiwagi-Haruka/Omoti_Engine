#define NOMINMAX
#include "Player.h"
#include "GameBase.h"
#include "Camera.h"
#include "Function.h"
#include "Input.h"
#include "Model/ModelManager.h"
#include "Object/Characters/Enemy/Base/BaseEnemy.h"
#include <algorithm>
#include <numbers>
#include "Object3d/Object3dCommon.h"
#include "PlayCommand/PlayCommand.h"
#include "Team/Team.h"
#ifdef USE_IMGUI
#include <imgui.h>
#endif // USE_IMGUI

Player::Player() {


	models_ = std::make_unique<PlayerModels>();
	
}

Player::~Player() { 

}

void Player::Initialize(Camera* camera) {

	state_ = State::kIdle;
	velocity_ = {0.0f, 0.0f, 0.0f};
	transform_ = {
	    .scale{1.0f, 1.0f, 1.0f},
        .rotate{0.0f, 0.0f, 0.0f},
        .translate{-5.0f, 3.6f, -5.0f}
    };
	camera_ = camera;

	isAlive = true;
	parameters_ = SetInit();
	models_->SetCamera(camera_);
	models_->SetPlayerTransform(transform_);
	models_->Initialize();
	hp_ = parameters_.hpMax_;
	bulletVelocity_ = {0, 0, 0};
	isDash = false;
	isJump = false;
	isfalling = false;
	isLevelUP = false;
	rotateTimer = 0.1f;
	damageTrigger_ = false;
	pendingDamage_ = 0;
	attack_ = std::make_unique<PlayerAttack>();
	attack_->SetCamera(camera_);
	attack_->SetTransform(transform_);
	attack_->SetModels(models_.get());
	attack_->Initialize();
	dashGauge_ = dashGaugeMax_;
	isDashGaugeRecovery_ = false;
	attackApproachActive_ = false;
	lockOnTarget_ = nullptr;
	playerAabb_ = AABB(transform_.translate - Vector3{0.5f, 1.0f, 0.5f}, transform_.translate + Vector3{0.5f, 1.0f, 0.5f});
}

void Player::SetAttackApproachTarget(const Vector3& target) {
	attackApproachTarget_ = target;
	attackApproachActive_ = true;
}

void Player::SetCamera(Camera* camera) {
	camera_ = camera;
	if (models_) {
		models_->SetCamera(camera_);
		if (Object3d* character = models_->GetCharacterObject3d()) {
			character->SetCamera(camera_);
			character->UpdateCameraMatrices();
		}
	}
	if (attack_) {
		attack_->SetCamera(camera_);
	}
}
void Player::SetCharacterType(const std::string& characterName) {
	if (models_) {
		models_->SetCharacterType(characterName);
		currentCharacterName_ = characterName;

		if (team_ && IsSizuku() && team_->GetActiveCharacterName() == characterName) {
			models_->SetCurrentAttribute(team_->GetActiveMemberAttribute());
		}
	}
	if (attack_) {
		attack_->SetCharacterName(characterName);
	}
}

Attribute Player::GetCurrentAttribute() const { return models_->GetCurrentAttribute(); }

void Player::SetCurrentAttribute(Attribute attribute) {
	if (models_ && IsSizuku()) {
		models_->SetCurrentAttribute(attribute);

		if (team_ && team_->GetActiveCharacterName() == currentCharacterName_) {
			team_->SetActiveMemberAttribute(attribute);
		}
	}
}

const BaseParameter& Player::GetCurrentBaseParameter() const {
	if (team_ && team_->GetHasMember(team_->GetActiveSlot())) {
		return team_->GetActiveBaseParameter();
	}
	return models_->GetCurrentBaseParameter();
}

const Parameter& Player::GetCurrentCombatParameter() const {
	if (team_ && team_->GetHasMember(team_->GetActiveSlot())) {
		return team_->GetActiveCombatParameter();
	}
	return models_->GetCurrentParameter();
}
void Player::Move() {
	const float speedMultiplier = team_ ? team_->GetMoveSpeedMultiplier() : 1.0f;
	const float maxMoveSpeed = parameters_.accelationMax * speedMultiplier;
	if (attackApproachActive_) {
		if (!attack_->IsAttacking() || attack_->IsFallingAttacking() || attack_->isSkillAttacking() || attack_->isSpecialAttacking()) {
			attackApproachActive_ = false;
		} else {
			Vector3 toTarget = attackApproachTarget_ - transform_.translate;
			toTarget.y = 0.0f;
			const float distanceSq = Function::LengthSquared(toTarget);
			const float stopDistanceSq = attackApproachStopDistance_ * attackApproachStopDistance_;
			const float attackRange = attackApproachRange_ * attackApproachRange_;
			isDash = false;
			if (distanceSq > attackRange) {
				attackApproachActive_ = false;
				return;
			}
			if (distanceSq > stopDistanceSq) {
				const Vector3 direction = Function::Normalize(toTarget);
				const float moveSpeed = std::min(attackApproachSpeed_, std::sqrt(distanceSq) - attackApproachStopDistance_);
				velocity_.x = direction.x * moveSpeed;
				velocity_.z = direction.z * moveSpeed;
				const float targetAngle = std::atan2(direction.x, direction.z);
				transform_.rotate.y = targetAngle;
			} else {
				velocity_.x = 0.0f;
				velocity_.z = 0.0f;
				attackApproachActive_ = false;
			}
			return;
		}
	}

	if (!attack_->IsCanMove()) {
		isDash = false;
		velocity_.x = 0.0f;
		velocity_.z = 0.0f;
		return;
	}

	// 入力方向を記録する変数
	Vector3 inputDirection = {0.0f, 0.0f, 0.0f};
	Vector3 inputAxis = {0.0f, 0.0f, 0.0f};
	bool hasInput = false;

	if (PlayCommand::GetInstance()->GetMOVE_LEFT() || PlayCommand::GetInstance()->GetMOVE_RIGHT()) {

		if (!PlayCommand::GetInstance()->GetMOVE_RIGHT()) {

			if (PlayCommand::GetInstance()->GetMOVE_LEFT()) {

				inputAxis.x = -1.0f;
				hasInput = true;
			}
		}

		if (!PlayCommand::GetInstance()->GetMOVE_LEFT()) {

			if (PlayCommand::GetInstance()->GetMOVE_RIGHT()) {
				inputAxis.x = 1.0f;
				hasInput = true;
			}
		}
	}
	if (PlayCommand::GetInstance()->GetMOVE_FRONT() || PlayCommand::GetInstance()->GetMOVE_BACK()) {

		if (!PlayCommand::GetInstance()->GetMOVE_FRONT()) {

			if (PlayCommand::GetInstance()->GetMOVE_BACK()) {
				inputAxis.z = -1.0f;
				hasInput = true;
			}
		}

		if (!PlayCommand::GetInstance()->GetMOVE_BACK()) {

			if (PlayCommand::GetInstance()->GetMOVE_FRONT()) {
				inputAxis.z = 1.0f;
				hasInput = true;
			}
		}
	}

	const Vector2 leftStick = Input::GetInstance()->GetJoyStickLXY();
	if (leftStick.x != 0.0f) {
		inputAxis.x = leftStick.x;
		hasInput = true;
	}
	if (leftStick.y != 0.0f) {
		inputAxis.z = leftStick.y;
		hasInput = true;
	}

	// 入力がある場合、その方向に向きを回転
	if (hasInput) {
		const float inputLength = std::sqrt(inputAxis.x * inputAxis.x + inputAxis.z * inputAxis.z);
		if (inputLength > 0.0f) {
			inputAxis.x /= inputLength;
			inputAxis.z /= inputLength;
		}

		const float cameraYaw = camera_ ? camera_->GetRotate().y : 0.0f;
		const Vector3 forward = {std::sinf(cameraYaw), 0.0f, std::cosf(cameraYaw)};
		const Vector3 right = {std::cosf(cameraYaw), 0.0f, -std::sinf(cameraYaw)};
		inputDirection = forward * inputAxis.z + right * inputAxis.x;

		const float accel = parameters_.accelationRate * (parameters_.SpeedUp + 1);
		float currentSpeed = velocity_.x * inputDirection.x + velocity_.z * inputDirection.z;
		if (currentSpeed < 0.0f) {
			currentSpeed = 0.0f;
		}
		const float nextSpeed = std::min(maxMoveSpeed, currentSpeed + accel);
		velocity_.x = inputDirection.x * nextSpeed * GameBase::GetInstance()->GetTimeScale();
		velocity_.z = inputDirection.z * nextSpeed * GameBase::GetInstance()->GetTimeScale();
		// 入力方向から目標角度を計算
		float targetAngle = std::atan2(inputDirection.x, inputDirection.z);

		// 現在の角度と目標角度の差を計算
		float angleDiff = targetAngle - transform_.rotate.y;

		// 角度を-π〜πの範囲に正規化
		while (angleDiff > std::numbers::pi_v<float>) {
			angleDiff -= 2.0f * std::numbers::pi_v<float>;
		}
		while (angleDiff < -std::numbers::pi_v<float>) {
			angleDiff += 2.0f * std::numbers::pi_v<float>;
		}

		// 滑らかに回転
		transform_.rotate.y = Function::Lerp(transform_.rotate.y, transform_.rotate.y + angleDiff, rotateTimer);
	}

	if (!hasInput) {
		isDash = false;
	} else {
		isDash = PlayCommand::GetInstance()->GetDASH();
	}

	if (!attack_->IsAttacking() && !attack_->IsFallingAttacking()) {
		if (hasInput) {
			models_->SetStateM(PlayableAnimationType::Walk);
		} else if (!attack_->isSkillAttacking() && !attack_->isSpecialAttacking()) {
			models_->SetStateM(PlayableAnimationType::Idle);
		}
	}

	if (inputAxis.x == 0.0f) {
		velocity_.x *= (1.0f - parameters_.decelerationRate);
		if (velocity_.x > -0.01f && velocity_.x < 0.01f) {
			velocity_.x = 0.0f;
		}
	}
	if (inputAxis.z == 0.0f) {
		velocity_.z *= (1.0f - parameters_.decelerationRate);
		if (velocity_.z > -0.01f && velocity_.z < 0.01f) {
			velocity_.z = 0.0f;
		}
	}

	velocity_.x = std::clamp(velocity_.x, -maxMoveSpeed, maxMoveSpeed);
	velocity_.z = std::clamp(velocity_.z, -maxMoveSpeed, maxMoveSpeed);
	if (dashGauge_ <= 0.0f) {
		dashGauge_ = 0.0f;
		isDash = false;
		isDashGaugeRecovery_ = true;
	}
	if (isDash) {
		if (!isDashGaugeRecovery_) {
		dashGauge_ -= dashGaugeDecrease_;
		velocity_.x *= parameters_.dashMagnification;
		velocity_.z *= parameters_.dashMagnification;
		}
	} else {
		dashGauge_ += dashGaugeRecovery_;
		if (dashGauge_ >= dashGaugeMax_) {
			dashGauge_ = dashGaugeMax_;
			if (isDashGaugeRecovery_) {
				isDashGaugeRecovery_ = false;
			}
		}

	}
	

	if (inputAxis.x < 0.0f) {
		bulletVelocity_.x = -1;
	}
	if (inputAxis.x > 0.0f) {
		bulletVelocity_.x = 1;
	}
}
void Player::FaceLockOnTarget() {
	if (!attack_->IsAnyAttackActive()) {
		return;
	}

	if (!lockOnTarget_ || !lockOnTarget_->GetIsAlive() || lockOnTarget_->IsDying() || lockOnTarget_->GetHP() <= 0) {
		return;
	}

	Vector3 toTarget = lockOnTarget_->GetPosition() - transform_.translate;
	toTarget.y = 0.0f;
	if (Function::LengthSquared(toTarget) <= 0.0001f) {
		return;
	}

	const float targetAngle = std::atan2(toTarget.x, toTarget.z);
	float angleDiff = targetAngle - transform_.rotate.y;
	while (angleDiff > std::numbers::pi_v<float>) {
		angleDiff -= 2.0f * std::numbers::pi_v<float>;
	}
	while (angleDiff < -std::numbers::pi_v<float>) {
		angleDiff += 2.0f * std::numbers::pi_v<float>;
	}
	transform_.rotate.y = Function::Lerp(transform_.rotate.y, transform_.rotate.y + angleDiff, rotateTimer);
}
void Player::Jump() {
	if (PlayCommand::GetInstance()->GetJUMP() && attack_->IsCanMove() && !isJump && !isfalling) {
		isJump = true;
		jumpTimer = 0.0f;
	}
	if (isJump) {
		velocity_.y = parameters_.jumpPower;

		if (jumpTimer >= parameters_.jumpTimerMax) {
			jumpTimer = 0.0f;
			isJump = false;
			isfalling = true;
		} else {
			jumpTimer += 0.1f * (1 / 60.0f);
		}
	}

	// ★ 落下攻撃を開始したら即座に落下状態に
	if (attack_->IsFallingAttacking() && isJump) {
		isJump = false;
		isfalling = true;
		jumpTimer = 0.0f;
	}
}

void Player::Falling() {

	if (isfalling) {

		// ★ 落下攻撃中は急降下
		if (attack_->IsFallingAttacking()) {
			velocity_.y -= parameters_.gravity * 3.0f; // 通常の3倍の速度で落下
			models_->SetStateM(PlayableAnimationType::FallAttack);
		} else {
			velocity_.y -= parameters_.gravity;
			models_->SetStateM(PlayableAnimationType::Idle);
		}

		if (transform_.translate.y <= 3.6f) {
			transform_.translate.y = 3.6f;
			velocity_.y = 0.0f;
			isfalling = false;

			// ★ 落下攻撃が地面に着いたら終了
			if (attack_->IsFallingAttacking()) {
				models_->SetStateM(PlayableAnimationType::Idle);
				attack_->EndAttack();
			}

			usedAirAttack = false;
		}
	}
}

void Player::Update() {
	attack_->SetTransform(transform_);
	attack_->SetAirState(isJump, isfalling);
	attack_->Update();
	Move();
	FaceLockOnTarget();
	Jump();
	Falling();

	// --- レベルアップ処理 ---
	if (parameters_.Level < parameters_.MaxLevel) {

		if (parameters_.EXP >= parameters_.MaxEXP) {

			parameters_.EXP -= parameters_.MaxEXP;
			parameters_.Level++;

			isLevelUP = true;
		}
	} else {
		if (parameters_.EXP > parameters_.MaxEXP) {
			parameters_.EXP = parameters_.MaxEXP;
		}
	}


	transform_.translate += velocity_;
	{
		const float radius = movementLimitRadius_;
		const float dx = transform_.translate.x - movementLimitCenter_.x;
		const float dz = transform_.translate.z - movementLimitCenter_.z;
		const float distSquared = dx * dx + dz * dz;
		if (distSquared > radius * radius) {
			const float dist = std::sqrt(distSquared);
			const float scale = radius / dist;
			transform_.translate.x = movementLimitCenter_.x + dx * scale;
			transform_.translate.z = movementLimitCenter_.z + dz * scale;
		}
	}

	models_->SetCamera(camera_);
	models_->SetPlayerTransform(transform_);
	models_->Update();
	attack_->SetTransform(transform_);
	attack_->UpdateAttachments();
	parameters_.hpMax_ = parameters_.hpMax_ * (1 + parameters_.HPUp);

	playerAabb_ = RigidBody::MakeAABB(transform_.translate, transform_.scale * 0.5f);

	// 死
	if (hp_ <= 0) {
		isAlive = false;
	}

	//  --- ダメージ後の無敵時間 ---
	if (isInvincible_) {
		invincibleTimer_ -= GameBase::GetInstance()->GetDeltaTime();
		if (invincibleTimer_ <= 0.0f) {
			isInvincible_ = false;
		}
	}
}

void Player::Draw(bool drawOutline) {

	models_->Draw(drawOutline);
	Object3dCommon::GetInstance()->DrawCommon();
	attack_->Draw();
}