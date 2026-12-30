#define NOMINMAX
#include "EnemySlowEffect.h"
#include "Camera.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace {

constexpr char kTexturePath[] = "Resources/3d/Effect/speed_down_gradient.png";

constexpr float kRotateSpeed = 3.14f;
constexpr float kWidthRate = 2.0f;
constexpr float kHeightRate = 2.0f;
constexpr float kOffsetY = 0.1f;
constexpr float kAlpha = 0.35f;

} // namespace

void EnemySlowEffect::BeginUpdate(float deltaTime) {
	activeCount_ = 0;

	// 回転更新
	angle_ += kRotateSpeed * deltaTime;
	angle_ = std::fmod(angle_, std::numbers::pi_v<float> * 2.0f);
}

void EnemySlowEffect::AddEnemy(const Vector3& position, const Vector3& scale) {

	// エフェクトが足りなければ生成
	if (activeCount_ >= effects_.size()) {
		effects_.push_back(std::make_unique<EffectData>());
	}

	auto& effect = *effects_[activeCount_++];

	const float width = std::max(scale.x, scale.z) * kWidthRate;
	const float height = scale.y * kHeightRate;
	const float feetY = position.y - scale.y * 0.5f;

	// 大きさ
	effect.transform.scale = {width, height, width};

	// Y軸回転
	effect.transform.rotate = {0.0f, angle_, 0.0f};

	// 敵の足元に追従
	effect.transform.translate = {position.x, feetY + height * 0.5f + kOffsetY, position.z};
}

void EnemySlowEffect::Draw(Camera* camera) {
	if (!camera) {
		return;
	}

	for (std::size_t i = 0; i < activeCount_; ++i) {
		auto& effect = *effects_[i];
		auto& primitive = effect.primitives[camera];

		// 初回のみ生成
		if (!primitive) {
			primitive = std::make_unique<Primitive>();
			primitive->Initialize(Primitive::OpenCylinder, kTexturePath);
			primitive->SetEnableLighting(false);
		}

		primitive->SetCamera(camera);
		primitive->SetTransform(effect.transform);
		primitive->SetColor({1.0f, 1.0f, 1.0f, kAlpha});

		primitive->Update();
		primitive->Draw();
	}
}

void EnemySlowEffect::Clear() {
	effects_.clear();
	activeCount_ = 0;
	angle_ = 0.0f;
}