#define NOMINMAX
#include "SizukuSpecial.h"
#include "GameBase.h"
#include "Model/ModelManager.h"
#include "ParticleManager.h"
#include "Fire/SizukuSpecialFire.h"
#include "Ice/SizukuSpecialIce.h"
#include "Imaginary/SizukuSpecialImaginary.h"
#include "Quantum/SizukuSpecialQuantum.h"
#include "Thunder/SizukuSpecialThunder.h"
#include "Wind/SizukuSpecialWind.h"
#include <algorithm>
#include <numbers>

namespace {
constexpr size_t kIceRainCount = 24;
constexpr const char* kParticleTexture = "Resources/2d/defaultParticle.png";
} // namespace

SizukuSpecial::SizukuSpecial()
    : fireSpecial_(std::make_unique<SizukuSpecialFire>()), iceSpecial_(std::make_unique<SizukuSpecialIce>()), windSpecial_(std::make_unique<SizukuSpecialWind>()),
      thunderSpecial_(std::make_unique<SizukuSpecialThunder>()), imaginarySpecial_(std::make_unique<SizukuSpecialImaginary>()), quantumSpecial_(std::make_unique<SizukuSpecialQuantum>()) {}
void SizukuSpecial::Initialize() {
	fireSpecial_->Initialize();
	iceSpecial_->Initialize();
	windSpecial_->Initialize();
	thunderSpecial_->Initialize();
	imaginarySpecial_->Initialize();
	quantumSpecial_->Initialize();
	animationTime_ = 0;
}
void SizukuSpecial::Start() {
	if (isStarted_) {
		End();
	}
	isStarted_ = true;
	isEnd_ = false;
	elapsedTime_ = animationTime_ = 0;
	damageId_ -= 2;
	rainDamageId_ = damageId_ + 1;
	switch (attribute_) {
	case Attribute::Fire:
		activeSpecial_ = fireSpecial_.get();
		break;
	case Attribute::Wind:
		activeSpecial_ = windSpecial_.get();
		break;
	case Attribute::Thunder:
		activeSpecial_ = thunderSpecial_.get();
		break;
	case Attribute::Imaginary:
		activeSpecial_ = imaginarySpecial_.get();
		break;
	case Attribute::Quantum:
		activeSpecial_ = quantumSpecial_.get();
		break;
	default:
		activeSpecial_ = iceSpecial_.get();
		break;
	}
	animationTimeMax_ = activeSpecial_->GetDuration();
	activeSpecial_->Start(Context());
}
void SizukuSpecial::Update() {
	if (!isStarted_)
		return;
	float dt = GameBase::GetInstance()->GetDeltaTime();
	elapsedTime_ += dt;
	animationTime_ = std::min(elapsedTime_, animationTimeMax_);
	activeSpecial_->Update(Context(), dt);
	if (elapsedTime_ >= animationTimeMax_)
		End();
}
void SizukuSpecial::End() {
	if (isStarted_ && activeSpecial_) {
		activeSpecial_->End();
	}
	isStarted_ = false;
	isEnd_ = true;
}
bool SizukuSpecial::IsFlowerDamaging() const {
	if (!isStarted_)
		return false;

	auto it = std::find_if(flowerDamageInfos_.begin(), flowerDamageInfos_.end(), [this](const flowerDamageInfo& info) { return info.attribute == attribute_; });
	if (it == flowerDamageInfos_.end()) {
		return elapsedTime_ >= 3.0f && elapsedTime_ < 5.0f;
	}
	return it != flowerDamageInfos_.end() && elapsedTime_ >= it->startElapsedTime && elapsedTime_ < it->endElapsedTime;


}
bool SizukuSpecial::IsRainDamaging() const { return isStarted_ && (attribute_ == Attribute::Ice || attribute_ == Attribute::None) && elapsedTime_ >= 5; }
void SizukuSpecial::Draw(Camera* camera) {
	if (!isStarted_) {
		return;
	}
		activeSpecial_->Draw(camera);
}