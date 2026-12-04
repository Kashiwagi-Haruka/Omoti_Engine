#define NOMINMAX
#include "GameScenePostEffectManager.h"

#include "GameBase.h"
#include "Object/Load/GameLoad.h"
#include "Object3d/Object3d.h"
#include "Object3d/Object3dCommon.h"
#include "Sprite.h"

#include <algorithm>
#include <cmath>

#ifdef USE_IMGUI
#include <imgui.h>
#endif

namespace {
constexpr int kBoxFilter = 0;
constexpr int kGaussianFilter = 1;
constexpr int kRadialFilter = 2;
constexpr int kIntroKernelSize = 15;
constexpr float kIntroDelay = 2.0f;
constexpr float kIntroFadeDuration = 1.0f;
constexpr float kHitDuration = 0.25f;
constexpr float kGrayscaleDuration = 0.5f;
constexpr float kCharacterDissolveDuration = 1.0f;
constexpr float kDefaultDissolveEdgeWidth = 0.02f;
constexpr Vector2 kRadialCenter = {0.5f, 0.5f};
constexpr Vector4 kWhite = {1.0f, 1.0f, 1.0f, 1.0f};
constexpr Vector4 kDissolveEdgeColor = {0.35f, 0.95f, 1.0f, 1.0f};
} // namespace

GameScenePostEffectManager::GameScenePostEffectManager()
    : vignetteColor_{}, characterStartColor_(kWhite), vignetteStrength_(0.0f), introElapsed_(0.0f), hitRemaining_(0.0f), grayscaleRemaining_(0.0f), characterDissolveElapsed_(0.0f),
      dissolveThreshold_(0.0f), dissolveEdgeWidth_(kDefaultDissolveEdgeWidth), characterDissolving_(false), dissolveEnabled_(false) {}

GameScenePostEffectManager::~GameScenePostEffectManager() = default;

void GameScenePostEffectManager::Initialize() {
	Finalize();

	vignetteColor_ = {255.0f, 255.0f, 255.0f};
	vignetteStrength_ = 10.0f;
	auto& effects = *Object3dCommon::GetInstance();
	effects.SetVignetteColor(vignetteColor_);
	effects.SetVignetteStrength(vignetteStrength_);
	effects.SetFullscreenFilterType(kGaussianFilter);
	effects.SetBoxFilterKernelSize(kIntroKernelSize);
	effects.SetRadialBlurWidth(0.04f);
	effects.SetRadialBlurSampleCount(2);
	effects.SetChromaticAberrationIntensity(0.02f);

	const auto texture = GameLoad::GetInstance()->GetTextureHandle("hitVinett");
	const auto& game = *GameBase::GetInstance();
	hitVignette_ = std::make_unique<Sprite>();
	hitVignette_->Initialize(texture);
	hitVignette_->SetPosition({0.0f, 0.0f});
	hitVignette_->SetScale({
	    static_cast<float>(GameBase::GetInstance()->GetScreenWidth()),
	    static_cast<float>(GameBase::GetInstance()->GetScreenHeight()),
	});
	hitVignette_->SetColor({1.0f, 1.0f, 1.0f, 0.0f});
	hitVignette_->Update();
}

void GameScenePostEffectManager::Finalize() {
	hitVignette_.reset();
	vignetteColor_ = {};
	characterStartColor_ = kWhite;
	vignetteStrength_ = 0.0f;
	introElapsed_ = 0.0f;
	hitRemaining_ = 0.0f;
	grayscaleRemaining_ = 0.0f;
	characterDissolveElapsed_ = 0.0f;
	dissolveThreshold_ = 0.0f;
	dissolveEdgeWidth_ = kDefaultDissolveEdgeWidth;
	characterDissolving_ = false;
	dissolveEnabled_ = false;

	auto& effects = *Object3dCommon::GetInstance();
	effects.SetVignetteStrength(0.0f);
	effects.SetVignetteColor(vignetteColor_);
	effects.SetFullscreenFilterType(kBoxFilter);
	effects.SetBoxFilterKernelSize(1);
	effects.SetGaussianFilterSigma(2.0f);
	effects.SetRadialBlurCenter(kRadialCenter);
	effects.SetRadialBlurWidth(0.01f);
	effects.SetRadialBlurSampleCount(10);
	effects.SetFullScreenGrayscaleEnabled(false);
	effects.SetFullScreenGrayscaleIntensity(1.0f);
	effects.SetFullScreenGrayscaleOverlayIntensity(0.0f);
	effects.SetGlitchEnabled(false);
	effects.SetGlitchIntensity(0.0f);
	effects.SetChromaticAberrationEnabled(false);
	effects.SetChromaticAberrationIntensity(0.0f);
	effects.SetDissolveEnabled(false);
	effects.SetDissolveThreshold(0.0f);
	effects.SetDissolveEdgeWidth(kDefaultDissolveEdgeWidth);
}

void GameScenePostEffectManager::UpdateIntro(float deltaTime) {
	auto& effects = *Object3dCommon::GetInstance();
	vignetteStrength_ = std::max(0.0f, vignetteStrength_ - 0.3f);
	effects.SetVignetteStrength(vignetteStrength_);

	const float endTime = kIntroDelay + kIntroFadeDuration;
	if (introElapsed_ >= endTime) {
		return;
	}

	introElapsed_ = std::min(endTime, introElapsed_ + deltaTime);
	const float progress = std::clamp((introElapsed_ - kIntroDelay) / kIntroFadeDuration, 0.0f, 1.0f);
	const float kernelSize = std::lerp(static_cast<float>(kIntroKernelSize), 1.0f, progress);
	effects.SetBoxFilterKernelSize(static_cast<int>(std::round(kernelSize)));
}

void GameScenePostEffectManager::SetDashing(bool isDashing) { Object3dCommon::GetInstance()->SetFullscreenFilterType(isDashing ? kRadialFilter : kGaussianFilter); }

void GameScenePostEffectManager::StartHitVignette() { hitRemaining_ = kHitDuration; }

void GameScenePostEffectManager::OnPlayerDamaged(bool survived) {
	grayscaleRemaining_ = survived ? kGrayscaleDuration : 0.0f;
	if (!survived) {
		Object3dCommon::GetInstance()->SetFullScreenGrayscaleEnabled(false);
	}
}

void GameScenePostEffectManager::UpdateCombatEffects(float deltaTime) {
	hitRemaining_ = std::max(0.0f, hitRemaining_ - deltaTime);
	grayscaleRemaining_ = std::max(0.0f, grayscaleRemaining_ - deltaTime);

	if (hitVignette_) {
		const float alpha = hitRemaining_ / kHitDuration;
		hitVignette_->SetColor({1.0f, 1.0f, 1.0f, alpha});
		hitVignette_->Update();
	}
	Object3dCommon::GetInstance()->SetFullScreenGrayscaleEnabled(grayscaleRemaining_ > 0.0f);
}

void GameScenePostEffectManager::Draw() const {
	if (hitVignette_ && hitRemaining_ > 0.0f) {
		hitVignette_->Draw();
	}
}

bool GameScenePostEffectManager::IsCharacterDissolving() const { return characterDissolving_; }

void GameScenePostEffectManager::StartCharacterDissolve(Object3d* character) {
	characterStartColor_ = character ? character->GetColor() : kWhite;
	characterDissolveElapsed_ = 0.0f;
	characterDissolving_ = true;
	dissolveEnabled_ = true;
	dissolveThreshold_ = 0.0f;
	ApplyCharacterDissolve(character, 0.0f);
}

bool GameScenePostEffectManager::UpdateCharacterDissolve(Object3d* character, float deltaTime) {
	if (!characterDissolving_) {
		return false;
	}

	characterDissolveElapsed_ += deltaTime;
	const float progress = std::clamp(characterDissolveElapsed_ / kCharacterDissolveDuration, 0.0f, 1.0f);
	dissolveEnabled_ = true;
	dissolveThreshold_ = progress;
	ApplyCharacterDissolve(character, progress);
	if (progress < 1.0f) {
		return false;
	}

	characterDissolving_ = false;
	characterDissolveElapsed_ = 0.0f;
	dissolveEnabled_ = false;
	dissolveThreshold_ = 0.0f;
	RestoreCharacterAppearance(character);
	return true;
}

void GameScenePostEffectManager::ApplyCharacterDissolve(Object3d* character, float progress) const {
	if (!character) {
		return;
	}

	Vector4 color = characterStartColor_;
	color.w *= 1.0f - progress;
	character->SetColor(color);
	character->SetDissolveEnabled(dissolveEnabled_);
	character->SetDissolveThreshold(dissolveThreshold_);
	character->SetDissolveEdgeWidth(dissolveEdgeWidth_);
	character->SetDissolveEdgeColor(kDissolveEdgeColor);
}

void GameScenePostEffectManager::RestoreCharacterAppearance(Object3d* character) const {
	if (character) {
		character->SetColor(characterStartColor_);
		character->SetDissolveEnabled(false);
		character->SetDissolveThreshold(0.0f);
	}
}

void GameScenePostEffectManager::DebugImGui() {
#ifdef USE_IMGUI
	if (ImGui::Begin("vinett")) {
		auto& effects = *Object3dCommon::GetInstance();
		if (ImGui::ColorEdit3("vinettcolor", &vignetteColor_.x)) {
			effects.SetVignetteColor(vignetteColor_);
		}
		if (ImGui::DragFloat("vinnettstrength", &vignetteStrength_, 0.1f)) {
			effects.SetVignetteStrength(vignetteStrength_);
		}

		float grayscale = effects.GetFullScreenGrayscaleIntensity();
		if (ImGui::SliderFloat("Grayscale Intensity", &grayscale, 0.0f, 1.0f)) {
			effects.SetFullScreenGrayscaleIntensity(grayscale);
		}
		bool glitchEnabled = effects.GetGlitchEnabled();
		if (ImGui::Checkbox("Glitch Enabled", &glitchEnabled)) {
			effects.SetGlitchEnabled(glitchEnabled);
		}
		float glitchIntensity = effects.GetGlitchIntensity();
		if (ImGui::SliderFloat("Glitch Intensity", &glitchIntensity, 0.0f, 1.0f)) {
			effects.SetGlitchIntensity(glitchIntensity);
		}

		const char* filterTypes[] = {"Box", "Gaussian", "Radial"};
		int filter = effects.GetFullscreenFilterType();
		if (ImGui::Combo("Fullscreen Filter", &filter, filterTypes, IM_ARRAYSIZE(filterTypes))) {
			effects.SetFullscreenFilterType(filter);
		}
		float sigma = effects.GetGaussianFilterSigma();
		if (ImGui::DragFloat("Gaussian Sigma", &sigma, 0.01f, 0.001f, 10.0f)) {
			effects.SetGaussianFilterSigma(sigma);
		}
		Vector2 center = effects.GetRadialBlurCenter();
		if (ImGui::DragFloat2("Radial Blur Center", &center.x, 0.01f, 0.0f, 1.0f)) {
			effects.SetRadialBlurCenter(center);
		}
		float width = effects.GetRadialBlurWidth();
		if (ImGui::DragFloat("Radial Blur Width", &width, 0.001f, 0.0f, 0.2f)) {
			effects.SetRadialBlurWidth(width);
		}
		int samples = effects.GetRadialBlurSampleCount();
		if (ImGui::DragInt("Radial Blur Samples", &samples, 1, 1, 32)) {
			effects.SetRadialBlurSampleCount(samples);
		}

		if (ImGui::Checkbox("Dissolve Enabled", &dissolveEnabled_)) {
			effects.SetDissolveEnabled(dissolveEnabled_);
		}
		if (ImGui::SliderFloat("Dissolve Threshold", &dissolveThreshold_, 0.0f, 1.0f)) {
			effects.SetDissolveThreshold(dissolveThreshold_);
		}
		if (ImGui::SliderFloat("Dissolve Edge Width", &dissolveEdgeWidth_, 0.0f, 0.5f)) {
			effects.SetDissolveEdgeWidth(dissolveEdgeWidth_);
		}
	}
	ImGui::End();
#endif
}