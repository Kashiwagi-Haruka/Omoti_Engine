#include "PlayerCamera.h"
#include "Option/GameSettings.h"
#include "GameBase.h"
#include "Camera.h"
#include "Input.h"

#include <imgui.h>
#include <random>
#include <cmath>
#include "Function.h"
PlayerCamera::PlayerCamera() {}
PlayerCamera::~PlayerCamera() {}
void PlayerCamera::Initialize() {

	transform_ = {
	    .scale{1.0f,        1.0f,      1.0f  },
        .rotate{orbitPitch_, orbitYaw_, 0.0f  },
        .translate{0.0f,        10.0f,     -50.0f}
    };

	camera_ = std::make_unique<Camera>();
	camera_->SetTransform(transform_);
}
void PlayerCamera::Update() {

	const Vector2 mouseMove = Input::GetInstance()->GetMouseMove();
	const Vector2 rightStick = Input::GetInstance()->GetJoyStickRXY();

	// ゲームの時間倍率を取得
	const float timeScale = GameBase::GetInstance()->GetTimeScale();

	float horizontal = GameSettings::horizontalSensitivity / 50.0f;
	float vertical = GameSettings::verticalSensitivity / 50.0f;

	if (GameSettings::invertHorizontal) {
		horizontal *= -1.0f;
	}

	if (GameSettings::invertVertical) {
		vertical *= -1.0f;
	}

	// 横回転
	orbitYaw_ += (mouseMove.x * mouseSensitivity_ + rightStick.x * stickSensitivity_) * horizontal * timeScale;

	// 縦回転
	orbitPitch_ += (mouseMove.y * mouseSensitivity_ - rightStick.y * stickSensitivity_) * vertical * timeScale;
	const float maxPitch = 1.2f;
	const float minPitch = -1.2f;
	if (orbitPitch_ > maxPitch) {
		orbitPitch_ = maxPitch;
	}
	if (orbitPitch_ < minPitch) {
		orbitPitch_ = minPitch;
	}

	const float distance = 15.0f;
	Vector3 orbitDir = {sinf(orbitYaw_) * cosf(orbitPitch_), -sinf(orbitPitch_), cosf(orbitYaw_) * cosf(orbitPitch_)};

	transform_.translate = playerPos - orbitDir * distance;
	transform_.rotate = {orbitPitch_, orbitYaw_, 0.0f};

	if (shakeTimer_ > 0.0f) {
		shakeTimer_ -= GameBase::GetInstance()->GetDeltaTime();
		if (shakeTimer_ < 0.0f) {
			shakeTimer_ = 0.0f;
		}
		const float decay = shakeDuration_ > 0.0f ? (shakeTimer_ / shakeDuration_) : 0.0f;
		const float strength = shakeAmplitude_ * decay;
		static std::mt19937 rng{std::random_device{}()};
		std::uniform_real_distribution<float> offsetDist(-1.0f, 1.0f);
		transform_.translate.x += offsetDist(rng) * strength;
		transform_.translate.y += offsetDist(rng) * strength;
	}

	camera_->SetTransform(transform_);
	camera_->Update();
}
Camera* PlayerCamera::GetCamera() { return camera_.get(); }
void PlayerCamera::StartShake(float durationSeconds) {
	shakeDuration_ = durationSeconds;
	shakeTimer_ = durationSeconds;
}
void PlayerCamera::SetOrbitRotation(const Vector3& rotate) {
	orbitPitch_ = rotate.x;
	orbitYaw_ = rotate.y;
	transform_.rotate = {orbitPitch_, orbitYaw_, 0.0f};
}
void PlayerCamera::LookAtFromPlayerPosition(const Vector3& targetPos) {
	Vector3 direction = targetPos - playerPos;
	if (Function::LengthSquared(direction) <= 0.0001f) {
		return;
	}

	direction = Function::Normalize(direction);
	orbitYaw_ = std::atan2(direction.x, direction.z);
	orbitPitch_ = std::asin(-direction.y);
	SetOrbitRotation({orbitPitch_, orbitYaw_, 0.0f});
}