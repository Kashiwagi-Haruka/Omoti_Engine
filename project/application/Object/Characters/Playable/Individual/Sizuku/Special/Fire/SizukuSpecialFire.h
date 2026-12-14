#pragma once
#include "Object/Characters/Playable/Individual/Sizuku/Special/SizukuSpecialAttributeBase.h"
#include "ParticleEmitter.h"
#include <memory>

class SizukuSpecialFire final : public SizukuSpecialAttributeBase {
private:
	std::unique_ptr<ParticleEmitter> mainEmitter_;
	std::unique_ptr<ParticleEmitter> subEmitter_;
	std::unique_ptr<ParticleEmitter> sparkEmitter_;

	Transform mainTransform_{};
	Transform subTransform_{};
	Transform sparkTransform_{};

	Vector3 damagePosition_{};
	Vector3 damageScale_{};

	bool emitted_ = false;

public:
	void Initialize() override;
	void Start(const SizukuSpecialContext& c) override;
	void Update(const SizukuSpecialContext& c, float dt) override;
	void Draw(Camera* camera) override;

	float GetDuration() const override { return 4.0f; }

	Vector3 GetDamagePosition() const override { return damagePosition_; }

	Vector3 GetDamageScale() const override { return damageScale_; }
};