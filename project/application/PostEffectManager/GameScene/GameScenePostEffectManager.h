#pragma once

#include "Vector3.h"
#include "Vector4.h"
#include <memory>

class Object3d;
class Sprite;

class GameScenePostEffectManager {
public:
	GameScenePostEffectManager();
	~GameScenePostEffectManager();

	void Initialize();
	void Finalize();
	void DebugImGui();

	void UpdateIntro(float deltaTime);
	void SetDashing(bool isDashing);
	void StartHitVignette();
	void OnPlayerDamaged(bool survived);
	void UpdateCombatEffects(float deltaTime);
	void Draw() const;

	bool IsCharacterDissolving() const;
	void StartCharacterDissolve(Object3d* character);
	bool UpdateCharacterDissolve(Object3d* character, float deltaTime);
	void RestoreCharacterAppearance(Object3d* character) const;

private:
	void ApplyCharacterDissolve(Object3d* character, float progress) const;

	std::unique_ptr<Sprite> hitVignette_;
	Vector3 vignetteColor_;
	Vector4 characterStartColor_;
	float vignetteStrength_;
	float introElapsed_;
	float hitRemaining_;
	float grayscaleRemaining_;
	float characterDissolveElapsed_;
	float dissolveThreshold_;
	float dissolveEdgeWidth_;
	bool characterDissolving_;
	bool dissolveEnabled_;
};