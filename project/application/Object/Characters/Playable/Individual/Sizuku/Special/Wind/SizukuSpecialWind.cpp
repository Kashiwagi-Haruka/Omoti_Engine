#include "SizukuSpecialWind.h"

#include "Camera.h"
#include "Object3d/Object3dCommon.h"

#include <algorithm>
#include <cmath>
#include <numbers>

// -----------------------------------------
// 初期化
// -----------------------------------------
void SizukuSpecialWind::Initialize() {

	for (auto& wing : wings_) {

		wing.object = std::make_unique<Primitive>();

		wing.object->Initialize(Primitive::PrimitiveName::Plane, "Resources/2d/Effect/WingEffect.png");

		wing.object->SetEnableLighting(false);

		wing.object->SetScale({kWingScale, kWingScale, kWingScale});

		wing.object->SetColor({1.0f, 1.0f, 1.0f, 1.0f});

		wing.isActive = false;
	}
}

// -----------------------------------------
// 必殺技開始
// -----------------------------------------
void SizukuSpecialWind::Start(const SizukuSpecialContext& c) {

	damagePosition_ = c.transform.translate;

	// 元の攻撃範囲を維持
	damageScale_ = {10.0f, 8.0f, 10.0f};

	spawnTimer_ = 0.0f;
	spawnAngle_ = 0.0f;

	for (auto& wing : wings_) {
		wing.isActive = false;
		wing.lifeTime = 0.0f;
		wing.angle = 0.0f;
	}

	// 最初の1枚を発生
	SpawnWing();

	Update(c, 0.0f);
}

// -----------------------------------------
// 羽を1枚発生
// -----------------------------------------
void SizukuSpecialWind::SpawnWing() {

	constexpr float kPi = std::numbers::pi_v<float>;

	for (auto& wing : wings_) {

		if (wing.isActive) {
			continue;
		}

		wing.isActive = true;
		wing.lifeTime = 0.0f;
		wing.angle = spawnAngle_;

		// 左右交互に発生
		spawnAngle_ = std::fmod(spawnAngle_ + kPi, 2.0f * kPi);

		break;
	}
}

// -----------------------------------------
// 更新
// -----------------------------------------
void SizukuSpecialWind::Update(const SizukuSpecialContext& c, float deltaTime) {

	constexpr float kPi = std::numbers::pi_v<float>;
	constexpr float kTwoPi = 2.0f * kPi;

	const Vector3& playerPosition = c.transform.translate;

	damagePosition_ = playerPosition;

	// 羽の寿命と角度を更新
	for (auto& wing : wings_) {

		if (!wing.isActive) {
			continue;
		}

		wing.lifeTime += deltaTime;

		if (wing.lifeTime >= kLifeTime) {
			wing.isActive = false;
			continue;
		}

		// 円運動
		wing.angle += kTwoPi * kRotationSpeed * deltaTime;
	}

	// 一定間隔で羽を発生
	spawnTimer_ += deltaTime;

	while (spawnTimer_ >= kSpawnInterval) {

		SpawnWing();

		spawnTimer_ -= kSpawnInterval;
	}

	// 座標・大きさ・透明度を更新
	for (auto& wing : wings_) {

		if (!wing.isActive) {
			continue;
		}

		// 寿命を0～1に正規化
		const float t = std::clamp(wing.lifeTime / kLifeTime, 0.0f, 1.0f);

		// XZ平面上の円運動
		const float x = std::cos(wing.angle) * kRadius;

		const float z = std::sin(wing.angle) * kRadius;

		// 徐々に上昇
		const float y = wing.lifeTime * kRiseSpeed;

		Vector3 position = {playerPosition.x + x, playerPosition.y + y, playerPosition.z + z};

		wing.object->SetTranslate(position);

		// 最初にフェードイン
		const float fadeIn = std::clamp(t / 0.1f, 0.0f, 1.0f);

		// 最後にフェードアウト
		const float fadeOut = std::clamp((1.0f - t) / 0.3f, 0.0f, 1.0f);

		const float alpha = fadeIn * fadeOut;

		// 羽の色
		wing.object->SetColor({1.0f, 1.0f, 1.0f, alpha});

		// 消える直前に少し小さくする
		const float scale = kWingScale * (1.0f - t * 0.3f);

		wing.object->SetScale({scale, scale, scale});

		// カメラの方向を向く
		if (c.camera) {

			Vector3 rotation = c.camera->GetRotate();

			// 羽を少し揺らす
			rotation.z += std::sin(wing.angle * 2.0f) * 0.35f;

			wing.object->SetRotate(rotation);
			wing.object->SetCamera(c.camera);

			wing.object->Update();
		}
	}
}

// -----------------------------------------
// 描画
// -----------------------------------------
void SizukuSpecialWind::Draw(Camera* camera) {

	if (!camera) {
		return;
	}

	Object3dCommon::GetInstance()->DrawCommon(Object3dCommon::DrawCommonType::NoCull);

	for (auto& wing : wings_) {

		if (!wing.isActive) {
			continue;
		}

		wing.object->SetCamera(camera);
		wing.object->UpdateCameraMatrices();
		wing.object->Draw();
	}

	Object3dCommon::GetInstance()->DrawCommon();
}

// -----------------------------------------
// 必殺技終了
// -----------------------------------------
void SizukuSpecialWind::End() {

	for (auto& wing : wings_) {
		wing.isActive = false;
		wing.lifeTime = 0.0f;
	}

	spawnTimer_ = 0.0f;
	spawnAngle_ = 0.0f;
}