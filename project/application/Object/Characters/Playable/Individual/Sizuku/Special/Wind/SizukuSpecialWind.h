#pragma once

#include "Object/Characters/Playable/Individual/Sizuku/Special/SizukuSpecialAttributeBase.h"
#include "Primitive/Primitive.h"

#include <array>
#include <memory>

class SizukuSpecialWind final : public SizukuSpecialAttributeBase {
private:
	// 羽の最大数
	static constexpr size_t kWingCount = 20;

	// 羽の大きさ
	static constexpr float kWingScale = 0.3f;

	// プレイヤーからの距離
	static constexpr float kRadius = 2.0f;

	// 1秒間の回転数
	static constexpr float kRotationSpeed = 1.0f;

	// 上昇速度
	static constexpr float kRiseSpeed = 1.5f;

	// 羽の寿命
	static constexpr float kLifeTime = 2.0f;

	// 発生間隔
	static constexpr float kSpawnInterval = 0.1f;

	struct Wing {
		std::unique_ptr<Primitive> object;

		float lifeTime = 0.0f;
		float angle = 0.0f;

		bool isActive = false;
	};

	std::array<Wing, kWingCount> wings_{};

	float spawnTimer_ = 0.0f;
	float spawnAngle_ = 0.0f;

	Vector3 damagePosition_{};
	Vector3 damageScale_{};

	void SpawnWing();

public:
	void Initialize() override;

	void Start(const SizukuSpecialContext& c) override;

	void Update(const SizukuSpecialContext& c, float deltaTime) override;

	void Draw(Camera* camera) override;

	void End() override;

	float GetDuration() const override { return 4.5f; }

	Vector3 GetDamagePosition() const override { return damagePosition_; }

	Vector3 GetDamageScale() const override { return damageScale_; }
};