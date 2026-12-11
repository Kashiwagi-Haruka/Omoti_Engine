#pragma once

#include "Animation/AnimationManager.h"
#include "Animation/SkinCluster.h"
#include "Camera.h"
#include "Function.h"
#include "Object/Characters/Playable/Base/PlayableBase.h"
#include "Object3d/Object3d.h"

#include <memory>
#include <optional>
#include <string>

class Yuzuki : public PlayableBase {
	std::unique_ptr<Object3d> yuzuki_;
	std::unique_ptr<Skeleton> yuzukiSkeleton_{};
	SkinCluster yuzukiSkinCluster_{};
	Animation::AnimationData blendedPoseAnimation_{};
	Matrix4x4 worldMatrix_{};
	Camera* camera_ = nullptr;

	const std::string animationGroupName_ = "sizuku";
	const float kAnimationBlendDuration_ = 0.3f;
	bool animationFinished_ = false;
	std::string desiredAnimationName_ = "Idle";

public:
	void Initialize();
	void SetAnimation(const std::string& name);
	void Update();
	void Draw();
	void SetCamera(Camera* camera);
	void SetTransform(const Transform& transform) { transform_ = transform; }
	std::optional<Matrix4x4> GetJointWorldMatrix(const std::string& jointName) const;
	bool IsAnimationFinished() const { return animationFinished_; }
	Object3d* GetObject3d() { return yuzuki_.get(); }
};
