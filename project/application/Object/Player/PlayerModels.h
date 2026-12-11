#pragma once
#include "Camera.h"
#include "Function.h"
#include "Object/Characters/Playable/Base/PlayableBase.h"
#include "Object/Characters/Playable/PlayableManager.h"
#include "Object/Characters/Playable/PlayableAnimationDefinition.h"
#include "Transform.h"
#include <vector>
#include <optional>
#include <string>
class PlayerModels {

private:
	PlayableAnimationType state_;
	std::vector<PlayableAnimationDefinition> animationDefinitions_;
	Camera* camera_;
	Transform player_;
	bool animationFinished_;
	PlayableManager playableManager_;
	PlayableBase* currentCharacter_ = nullptr;

public:
	PlayerModels();
	~PlayerModels();
	void SetCamera(Camera* camera) { camera_ = camera; };
	void SetPlayerTransform(Transform player) { player_ = player; };
	void SetStateM(PlayableAnimationType state) { state_ = state; }
	void SetCharacterType(const std::string& characterName);
	void Initialize();
	void Update();
	void Draw(bool drawOutline = true);
	std::optional<Matrix4x4> GetJointWorldMatrix(const std::string& jointName) const;
	bool IsAttackAnimationFinished() const;
	Object3d* GetCharacterObject3d();
	Attribute GetCurrentAttribute() const;
	void SetCurrentAttribute(Attribute attribute);
	const BaseParameter& GetCurrentBaseParameter() const;
	const Parameter& GetCurrentParameter() const;
};