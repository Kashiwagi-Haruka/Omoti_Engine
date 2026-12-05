#define NOMINMAX
#include "SwitchEnemyAttack.h"
#include "Camera.h"
#include "GameBase.h"
#include "Model/ModelManager.h"

SwitchEnemyAttack::SwitchEnemyAttack() {

	object_ = std::make_unique<Object3d>();
}

void SwitchEnemyAttack::Initialize(Camera* camera) {
	camera_ = camera;
	object_->Initialize();
	object_->SetModel("EnemyAttack");
	object_->SetCamera(camera_);
}

void SwitchEnemyAttack::SetCamera(Camera* camera) {
	camera_ = camera;
	if (object_) {
		object_->SetCamera(camera_);
		object_->UpdateCameraMatrices();
	}
}

void SwitchEnemyAttack::Start(const Transform& enemyTransform) {
	state_ = State::SwingDown;
	timer_ = 0.0f;
	hitActive_ = true;
	hasDealtDamage_ = false;
	// 敵の少し前＆上に出す
	transform_ = enemyTransform;
	transform_.translate.y += 1.0f;
	transform_.translate.x -= 0.5f;

	// 初期は持ち上げた角度
	transform_.rotate.z = -1.2f;

	object_->SetTransform(transform_);
}

void SwitchEnemyAttack::Update() {
	if (state_ == State::Idle)
		return;

	timer_ += GameBase::GetInstance()->GetDeltaTime();
	float t = std::min(timer_ / swingTime_, 1.0f);

	// 鎌を振り下ろす回転
	transform_.rotate.z = -1.2f + 2.4f * t;

	object_->SetTransform(transform_);
	object_->Update();

	if (t >= 1.0f) {
		state_ = State::End;
		hitActive_ = false;
	}

	if (state_ == State::End) {
		state_ = State::Idle;
	}
}
void SwitchEnemyAttack::Cancel() {
	state_ = State::Idle;
	timer_ = 0.0f;
	hitActive_ = false;
	hasDealtDamage_ = false;
}
void SwitchEnemyAttack::Draw() {
	if (state_ != State::Idle) {
		object_->Draw();
	}
}

bool SwitchEnemyAttack::ConsumeHit() {
	if (!hitActive_ || hasDealtDamage_) {
		return false;
	}
	hasDealtDamage_ = true;
	return true;
}