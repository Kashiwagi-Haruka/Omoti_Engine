#include "SizukuSpecialFire.h"
#include "Function.h"
#include "Object/Characters/Playable/Individual/Sizuku/Special/SIzukuSpecialParticle.h"
#include <numbers>

void SizukuSpecialFire::Initialize() {

	const char* texturePath = "Resources/2d/Effect/FireParticle.png";

	mainEmitter_ = CreateSpecialEmitter("sizukuSpecialFireMain", texturePath);

	subEmitter_ = CreateSpecialEmitter("sizukuSpecialFireSub", texturePath);

	sparkEmitter_ = CreateSpecialEmitter("sizukuSpecialFireSpark", texturePath);
}

void SizukuSpecialFire::Start(const SizukuSpecialContext& c) {

	emitted_ = false;

	// 爆発の中心座標
	damagePosition_ = c.transform.translate;
	damagePosition_.y += 4.0f;

	damageScale_ = {12.0f, 10.0f, 12.0f};

	// ========================================
	// 外側の炎
	// ========================================

	mainTransform_ = c.transform;
	mainTransform_.translate = damagePosition_;
	mainTransform_.scale = {0.6f, 0.6f, 0.6f};

	mainEmitter_->SetTransform(mainTransform_);
	mainEmitter_->SetCount(800);
	mainEmitter_->SetFrequency(0.0f);

	mainEmitter_->SetAreaMin({0.0f, 0.0f, 0.0f});
	mainEmitter_->SetAreaMax({0.0f, 0.0f, 0.0f});

	mainEmitter_->SetAcceleration({0.0f, -3.0f, 0.0f});

	mainEmitter_->SetEmissionAngle(std::numbers::pi_v<float> * 2.0f);

	mainEmitter_->SetEmissionSpeed(20.0f);
	mainEmitter_->SetLife(1.6f);

	mainEmitter_->SetBeforeColor({1.0f, 1.0f, 1.0f, 1.0f});

	mainEmitter_->SetAfterColor({1.0f, 0.2f, 0.05f, 0.0f});

	// ========================================
	// 内側の炎
	// ========================================

	subTransform_ = c.transform;
	subTransform_.translate = damagePosition_;
	subTransform_.scale = {0.35f, 0.35f, 0.35f};

	subEmitter_->SetTransform(subTransform_);
	subEmitter_->SetCount(500);
	subEmitter_->SetFrequency(0.0f);

	subEmitter_->SetAreaMin({0.0f, 0.0f, 0.0f});
	subEmitter_->SetAreaMax({0.0f, 0.0f, 0.0f});

	subEmitter_->SetAcceleration({0.0f, -2.0f, 0.0f});

	subEmitter_->SetEmissionAngle(std::numbers::pi_v<float> * 2.0f);

	subEmitter_->SetEmissionSpeed(11.0f);
	subEmitter_->SetLife(1.3f);

	subEmitter_->SetBeforeColor({1.0f, 0.9f, 0.5f, 1.0f});

	subEmitter_->SetAfterColor({1.0f, 0.3f, 0.0f, 0.0f});

	// ========================================
	// 火の粉
	// ========================================

	sparkTransform_ = c.transform;
	sparkTransform_.translate = damagePosition_;
	sparkTransform_.scale = {0.15f, 0.15f, 0.15f};

	sparkEmitter_->SetTransform(sparkTransform_);
	sparkEmitter_->SetCount(300);
	sparkEmitter_->SetFrequency(0.0f);

	sparkEmitter_->SetAreaMin({0.0f, 0.0f, 0.0f});
	sparkEmitter_->SetAreaMax({0.0f, 0.0f, 0.0f});

	sparkEmitter_->SetAcceleration({0.0f, -6.0f, 0.0f});

	sparkEmitter_->SetEmissionAngle(std::numbers::pi_v<float> * 2.0f);

	sparkEmitter_->SetEmissionSpeed(26.0f);
	sparkEmitter_->SetLife(1.8f);

	sparkEmitter_->SetBeforeColor({1.0f, 1.0f, 0.7f, 1.0f});

	sparkEmitter_->SetAfterColor({1.0f, 0.4f, 0.0f, 0.0f});
}

void SizukuSpecialFire::Update(const SizukuSpecialContext& c, float) {

	// 1秒後に一度だけ爆発
	if (!emitted_ && c.elapsedTime >= 1.0f) {

		// 爆発位置を確定
		damagePosition_ = c.transform.translate;
		damagePosition_.y += 4.0f;

		mainTransform_.translate = damagePosition_;
		subTransform_.translate = damagePosition_;
		sparkTransform_.translate = damagePosition_;

		mainEmitter_->SetTransform(mainTransform_);
		subEmitter_->SetTransform(subTransform_);
		sparkEmitter_->SetTransform(sparkTransform_);

		// 一斉発射
		mainEmitter_->Emit();
		subEmitter_->Emit();
		sparkEmitter_->Emit();

		emitted_ = true;
	}
}

void SizukuSpecialFire::Draw(Camera* camera) {
	mainEmitter_->Draw(camera);
	subEmitter_->Draw(camera);
	sparkEmitter_->Draw(camera);
}