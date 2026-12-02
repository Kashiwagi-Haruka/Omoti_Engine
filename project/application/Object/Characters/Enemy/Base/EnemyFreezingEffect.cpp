#include "EnemyFreezingEffect.h"

#include "Camera.h"
#include "Function.h"
#include "Primitive/Primitive.h"
#include "Vector3.h"

namespace {
constexpr char kTexturePath[] = "Resources/2d/Effect/freezingEffect[.png";
constexpr float kIntervalSeconds = 0.12f;
constexpr float kLifetimeSeconds = 0.54f;
constexpr float kRiseSpeed = 3.0f;
constexpr float kParticleScale = 0.65f;
} // namespace

EnemyFreezingEffect::EnemyFreezingEffect() {
	for (auto& particle : particles_) {
		particle = std::make_unique<Primitive>();
		particle->SetEditorRegistrationEnabled(false);
		particle->Initialize(Primitive::Plane, kTexturePath);
		particle->SetEnableLighting(false);
	}
}

EnemyFreezingEffect::~EnemyFreezingEffect() = default;

void EnemyFreezingEffect::Draw(Camera* camera, const Vector3& origin, float elapsedSeconds) {
	if (!camera) {
		return;
	}

	// カメラの向きだけを取り出し、位置は粒子ごとに設定する。
	Matrix4x4 billboard = Function::Inverse(camera->GetViewMatrix());
	billboard.m[3][0] = 0.0f;
	billboard.m[3][1] = 0.0f;
	billboard.m[3][2] = 0.0f;

	const Matrix4x4 scale = Function::MakeScaleMatrix({kParticleScale, kParticleScale, kParticleScale});
	const Matrix4x4 facingCamera = Function::Multiply(scale, billboard);
	const int latestEmission = static_cast<int>(elapsedSeconds / kIntervalSeconds);

	for (int slot = 0; slot < kParticleCount; ++slot) {
		const int emission = latestEmission - (kParticleCount - 1 - slot);
		if (emission < 0) {
			continue;
		}

		const float age = elapsedSeconds - emission * kIntervalSeconds;
		if (age >= kLifetimeSeconds) {
			continue;
		}

		Vector3 position = origin;
		position.y += kRiseSpeed * age;
		const Matrix4x4 translation = Function::MakeTranslateMatrix(position);
		const float alpha = 1.0f - age / kLifetimeSeconds;

		auto& particle = *particles_[slot];
		particle.SetCamera(camera);
		particle.SetColor({1.0f, 1.0f, 1.0f, alpha});
		particle.SetWorldMatrix(Function::Multiply(facingCamera, translation));
		particle.UpdateCameraMatrices();
		particle.Draw();
	}
}