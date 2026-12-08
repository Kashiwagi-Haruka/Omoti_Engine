#include "CameraController.h"
#include "Camera.h"
#include "Function.h"
#include "GameBase.h"
#include "Input.h"
#include "PlayCommand/PlayCommand.h"
#include <algorithm>
#include <numbers>
#ifdef USE_IMGUI
#include "ImGui.h"
#endif

namespace {

float NormalizeAngle(float angle) {
	const float twoPi = 2.0f * std::numbers::pi_v<float>;
	while (angle > std::numbers::pi_v<float>) {
		angle -= twoPi;
	}
	while (angle < -std::numbers::pi_v<float>) {
		angle += twoPi;
	}
	return angle;
}

Vector3 LerpRotationShortest(const Vector3& start, const Vector3& end, float ratio) {
	return {
	    Function::Lerp(start.x, start.x + NormalizeAngle(end.x - start.x), ratio),
	    Function::Lerp(start.y, start.y + NormalizeAngle(end.y - start.y), ratio),
	    Function::Lerp(start.z, start.z + NormalizeAngle(end.z - start.z), ratio),
	};
}
float SmoothStep(float ratio) { return ratio * ratio * (3.0f - 2.0f * ratio); }
} // namespace
void CameraController::Initialize() {
	playerCamera_ = std::make_unique<PlayerCamera>();
	playerCamera_->Initialize();

	lockOnCamera_ = std::make_unique<LockOnCamera>();
	lockOnCamera_->Initialize();

	normalAttackCamera_ = std::make_unique<NormalAttackCamera>();
	normalAttackCamera_->Initialize();

	sizukuSpecialCamera_ = std::make_unique<SizukuSpecialCamera>();
	sizukuSpecialCamera_->Initialize();

	blendCamera_ = std::make_unique<Camera>();
	switchStartTransform_ = playerCamera_->GetTransform();
	blendCamera_->SetTransform(switchStartTransform_);
	blendCamera_->Update();
	camera_ = blendCamera_.get();
}

void CameraController::Update() {

	constexpr float kNormalAttackCameraReturnDelay = 0.8f;
	if (!isCameraSwitching_ && hasPendingCameraMode_) {
		cameraMode_ = pendingCameraMode_;
		hasPendingCameraMode_ = false;
	}

	if (PlayCommand::GetInstance()->GetNORMAL_ATTACK_PUSH()) {
		normalAttackIdleTimer_ = 0.0f;
	} else {
		normalAttackIdleTimer_ += GameBase::GetInstance()->GetDeltaTime();
	}

	if (autoLockOnTimer_ > 0.0f) {
		autoLockOnTimer_ -= GameBase::GetInstance()->GetDeltaTime();
		if (autoLockOnTimer_ <= 0.0f) {
			ReturnToPlayerCamera();
		}
	}

	if (cameraMode_ == CameraMode::kNormalAttackCamera && normalAttackIdleTimer_ >= kNormalAttackCameraReturnDelay) {
		RequestCameraMode(CameraMode::kPlayerCamera);
		autoLockOnTimer_ = 0.0f;
		lockOnCamera_->ClearTarget();
		normalAttackCamera_->ClearTarget();
	}

	const Vector2 mouseMove = Input::GetInstance()->GetMouseMove();
	const Vector2 rightStick = Input::GetInstance()->GetJoyStickRXY();
	const bool isCameraMoved = mouseMove.x != 0.0f || mouseMove.y != 0.0f || rightStick.x != 0.0f || rightStick.y != 0.0f;
	const bool canCameraInputReturnToPlayerCamera = cameraMode_ == CameraMode::kLockOnCamera;
	if (isCameraMoved && canCameraInputReturnToPlayerCamera) {
		InheritPlayerCameraRotation(cameraMode_);
		RequestCameraMode(CameraMode::kPlayerCamera);
		autoLockOnTimer_ = 0.0f;
	}
	if (preCameraMode_ != cameraMode_ && cameraMode_ == CameraMode::kPlayerCamera) {
		InheritPlayerCameraRotation(preCameraMode_);
	}

	playerCamera_->SetPlayerPos(playerPos);
	playerCamera_->Update();
	const Transform playerView = playerCamera_->GetTransform();

	for (TargetOrbitCamera* orbitCamera : {
	         static_cast<TargetOrbitCamera*>(lockOnCamera_.get()),
	         static_cast<TargetOrbitCamera*>(normalAttackCamera_.get()),
	     }) {
		orbitCamera->SetPlayerPos(playerPos);
		orbitCamera->SetFollowPosition(playerView.translate);
		orbitCamera->SetOrbitPitch(playerView.rotate.x);
		orbitCamera->Update();
	}

	sizukuSpecialCamera_->Update();
	if (cameraMode_ == CameraMode::kSizukuSpecialCamera && sizukuSpecialCamera_->GetIsEnd()) {
		ReturnToPlayerCamera();
	}
	Transform targetTransform = playerCamera_->GetTransform();
	if (cameraMode_ == CameraMode::kLockOnCamera) {
		targetTransform = lockOnCamera_->GetTransform();
	} else if (cameraMode_ == CameraMode::kNormalAttackCamera) {
		targetTransform = normalAttackCamera_->GetTransform();
	} else if (cameraMode_ == CameraMode::kSizukuSpecialCamera) {
		targetTransform = sizukuSpecialCamera_->GetTransform();
	}

	const bool cameraModeChanged = preCameraMode_ != cameraMode_;
	const bool restartLockOnBlend = restartLockOnBlend_ && cameraMode_ == CameraMode::kLockOnCamera && autoLockOnTimer_ > 0.0f;
	restartLockOnBlend_ = false;

	if (cameraModeChanged || restartLockOnBlend) {
		const bool wasSwitching = isCameraSwitching_;
		isCameraSwitching_ = true;
		cameraSwitchTimer_ = 0.0f;
		switchStartTransform_ = blendCamera_->GetTransform();
		if (cameraModeChanged && IsPlayerCameraTransition(preCameraMode_, cameraMode_)) {
			cameraSwitchDuration_ = kPlayerCameraSwitchDuration_;
		} else if (cameraModeChanged && preCameraMode_ == CameraMode::kNormalAttackCamera && cameraMode_ == CameraMode::kLockOnCamera) {
			cameraSwitchDuration_ = kNormalAttackToLockOnSwitchDuration_;
		} else if (cameraModeChanged || !wasSwitching) {
			cameraSwitchDuration_ = kDefaultCameraSwitchDuration_;
		}
	}

	if (restartLockOnBlend) {
		blendCamera_->SetTransform(switchStartTransform_);
	} else if (isCameraSwitching_) {
		cameraSwitchTimer_ += GameBase::GetInstance()->GetDeltaTime();
		const float linearT = std::clamp(cameraSwitchTimer_ / cameraSwitchDuration_, 0.0f, 1.0f);
		const float t = SmoothStep(linearT);
		Transform blendedTransform = targetTransform;
		blendedTransform.translate = Function::Lerp(switchStartTransform_.translate, targetTransform.translate, t);
		blendedTransform.rotate = LerpRotationShortest(switchStartTransform_.rotate, targetTransform.rotate, t);
		blendCamera_->SetTransform(blendedTransform);
		if (linearT >= 1.0f) {
			isCameraSwitching_ = false;
		}
	} else {
		blendCamera_->SetTransform(targetTransform);
	}

	blendCamera_->Update();
	camera_ = blendCamera_.get();
#ifdef USE_IMGUI

	if (ImGui::Begin("CameraMode")) {
		ImGui::Text("Now");
		switch (cameraMode_) {
		case CameraController::CameraMode::kPlayerCamera:
			ImGui::Text("playerCamera");
			break;
		case CameraController::CameraMode::kLockOnCamera:
			ImGui::Text("kLockCamera");
			break;
		case CameraController::CameraMode::kNormalAttackCamera:
			ImGui::Text("AttackCamera");
			break;
		case CameraController::CameraMode::kSizukuSpecialCamera:
			ImGui::Text("SizukuSpecialCamera");
			break;
		default:
			break;
		}
		ImGui::Text("Pre");
		switch (preCameraMode_) {
		case CameraController::CameraMode::kPlayerCamera:
			ImGui::Text("playerCamera");
			break;
		case CameraController::CameraMode::kLockOnCamera:
			ImGui::Text("kLockCamera");
			break;
		case CameraController::CameraMode::kNormalAttackCamera:
			ImGui::Text("AttackCamera");
			break;
		case CameraController::CameraMode::kSizukuSpecialCamera:
			ImGui::Text("SizukuSpecialCamera");
			break;
		default:
			break;
		}
	}
	ImGui::End();

#endif // USE_IMGUI

	preCameraMode_ = cameraMode_;
}

void CameraController::InheritPlayerCameraRotation(CameraMode sourceMode) {
	if (sourceMode == CameraMode::kLockOnCamera) {
		playerCamera_->SetOrbitRotation(lockOnCamera_->GetTransform().rotate);
	} else if (sourceMode == CameraMode::kNormalAttackCamera) {
		playerCamera_->SetOrbitRotation(normalAttackCamera_->GetTransform().rotate);
	}
}
bool CameraController::IsPlayerCameraTransition(CameraMode from, CameraMode to) const { return from == CameraMode::kPlayerCamera || to == CameraMode::kPlayerCamera; }
void CameraController::RequestCameraMode(CameraMode mode) {
	if (isCameraSwitching_) {
		pendingCameraMode_ = mode;
		hasPendingCameraMode_ = true;
		return;
	}
	cameraMode_ = mode;
}
void CameraController::ReturnToPlayerCamera() {
	if (cameraMode_ != CameraMode::kPlayerCamera) {
		InheritPlayerCameraRotation(cameraMode_);
	}
	RequestCameraMode(CameraMode::kPlayerCamera);
	autoLockOnTimer_ = 0.0f;
	normalAttackIdleTimer_ = 1.0f;
	lockOnCamera_->ClearTarget();
	normalAttackCamera_->ClearTarget();
}

Camera* CameraController::GetCamera() { return camera_; }
void CameraController::SetPlayerTransform(const Transform& transform) {
	playerPos = transform.translate;
	sizukuSpecialCamera_->SetPlayerTransform(transform);
}
void CameraController::SetSizukuSpecialCameraActive(bool isActive, Attribute attribute) {
	if (isActive && !isSizukuSpecialCameraActive_) {
		isSizukuSpecialCameraActive_ = true;
		autoLockOnTimer_ = 0.0f;
		lockOnCamera_->ClearTarget();
		normalAttackCamera_->ClearTarget();
		RequestCameraMode(CameraMode::kSizukuSpecialCamera);
		sizukuSpecialCamera_->SetAttribute(attribute);
		sizukuSpecialCamera_->Start();
	} else if (!isActive) {
		isSizukuSpecialCameraActive_ = false;
		if (cameraMode_ != CameraMode::kSizukuSpecialCamera && pendingCameraMode_ != CameraMode::kSizukuSpecialCamera) {
			return;
		}
		hasPendingCameraMode_ = false;
		ReturnToPlayerCamera();
	}
}
void CameraController::StartShake(float durationSeconds) { playerCamera_->StartShake(durationSeconds); }
void CameraController::LookAtFromPlayerPosition(const Vector3& targetPos) {
	ReturnToPlayerCamera();
	playerCamera_->LookAtFromPlayerPosition(targetPos);
}

void CameraController::SetLockOnTarget(const Vector3& targetPos, float durationSeconds) {
	lockOnCamera_->SetTargetPos(targetPos);
	normalAttackIdleTimer_ = 0.0f;
	autoLockOnTimer_ = durationSeconds;
	if (cameraMode_ == CameraMode::kLockOnCamera) {
		restartLockOnBlend_ = true;
		return;
	}
	RequestCameraMode(CameraMode::kLockOnCamera);
}

void CameraController::UpdateLockOnTargetPosition(const Vector3& targetPos) { lockOnCamera_->SetTargetPos(targetPos); }

void CameraController::SetNormalAttackTarget(const Vector3& targetPos) {
	normalAttackCamera_->SetTargetPos(targetPos);
	normalAttackIdleTimer_ = 0.0f;
	autoLockOnTimer_ = 0.0f;
	lockOnCamera_->ClearTarget();
	RequestCameraMode(CameraMode::kNormalAttackCamera);
}
void CameraController::ClearAttackCameraTarget() { ReturnToPlayerCamera(); }