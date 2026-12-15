#include "LightManager.h"

#include "Object/Player/Player.h"
#include "Object3d/Object3dCommon.h"

#include <cmath>
#include <numbers>

#ifdef USE_IMGUI
#include <imgui.h>
#endif

void LightManager::Initialize() {
	Object3dCommon::GetInstance()->SetEnvironmentMapTexture("Resources/SkyBox/sky.dds");

	activePointLightCount_ = 3;
	pointLights_[0].color = {1.0f, 1.0f, 1.0f, 1.0f};
	pointLights_[0].position = {-75.0f, 10.0f, -75.0f};
	pointLights_[0].intensity = 1.0f;
	pointLights_[0].radius = 10.0f;
	pointLights_[0].decay = 0.7f;
	pointLights_[1].color = {1.0f, 0.9f, 0.9f, 1.0f};
	pointLights_[1].position = {75.0f, 5.0f, 75.0f};
	pointLights_[1].intensity = 0.0f;
	pointLights_[1].radius = 10.0f;
	pointLights_[1].decay = 0.7f;
	pointLights_[2].color = {0.4f, 0.4f, 1.0f, 1.0f};
	pointLights_[2].position = {-75.0f, 5.0f, 75.0f};
	pointLights_[2].intensity = 1.0f;
	pointLights_[2].radius = 5.0f;
	pointLights_[2].decay = 0.7f;

	directionalLight_.color = {76.0f / 255.0f, 96.0f / 255.0f, 178.0f / 255.0f, 1.0f};
	directionalLight_.direction = {0.0f, -1.0f, 0.5f};
	directionalLight_.intensity = 1.0f;

// 必殺技用スポットライト
	activeSpotLightCount_ = 1;

	specialLightT_ = 0.0f;

	auto& spot = spotLights_[0];

	spot.color = {1.0f, 1.0f, 1.0f, 1.0f};
	spot.position = {0.0f, 8.0f, 0.0f};

	// 真上から真下に照らす
	spot.direction = {0.0f, -1.0f, 0.0f};

	spot.intensity = 0.0f;
	spot.distance = 20.0f;
	spot.decay = 1.5f;

	// 外側の角度 25度
	spot.cosAngle = std::cos(25.0f * std::numbers::pi_v<float> / 180.0f);

	// 内側の角度 15度
	spot.cosFalloffStart = std::cos(15.0f * std::numbers::pi_v<float> / 180.0f);

	ApplyLights();
}

void LightManager::Update(Player& player) {
	if (player.GetIsSkillAttack()) {
		pointLights_[1].intensity = 1.0f;
		const Vector3 skillPosition = player.GetSkillPosition();
		pointLights_[1].position = {skillPosition.x, skillPosition.y + 4.0f, skillPosition.z};
	} else {
		pointLights_[1].intensity = 0.0f;
		const Vector3 playerPosition = player.GetPosition();
		pointLights_[1].position = {playerPosition.x, playerPosition.y + 4.0f, playerPosition.z};
	}

	const Vector3 playerPosition = player.GetPosition();

	pointLights_[2].position = {playerPosition.x, playerPosition.y + 2.0f, playerPosition.z};

	// 必殺技のライト演出
	UpdateSpecialLight(player);

	// ライトを反映
	ApplyLights();
}
void LightManager::UpdateSpecialLight(Player& player) {

	const bool isSpecial = player.IsSpecialAttacking();

	// 必殺技開始時は暗くする
	// 必殺技終了時は明るさを戻す
	const float target = isSpecial ? 1.0f : 0.0f;

	const float speed = isSpecial ? 0.15f : 0.08f;

	specialLightT_ = std::lerp(specialLightT_, target, speed);

	// 補間の端数をなくす
	if (std::abs(specialLightT_ - target) < 0.001f) {
		specialLightT_ = target;
	}

	// 必殺技中の属性色を取得
	if (isSpecial) {

		switch (player.GetCurrentAttribute()) {

		case Attribute::Fire:
			specialLightColor_ = {1.0f, 0.15f, 0.03f, 1.0f};
			break;

		case Attribute::Ice:
			specialLightColor_ = {0.15f, 0.75f, 1.0f, 1.0f};
			break;

		case Attribute::Wind:
			specialLightColor_ = {0.1f, 1.0f, 0.55f, 1.0f};
			break;

		case Attribute::Thunder:
			specialLightColor_ = {0.7f, 0.15f, 1.0f, 1.0f};
			break;

		case Attribute::Imaginary:
			specialLightColor_ = {1.0f, 0.75f, 0.1f, 1.0f};
			break;

		case Attribute::Quantum:
			specialLightColor_ = {0.25f, 0.1f, 1.0f, 1.0f};
			break;

		default:
			specialLightColor_ = {1.0f, 1.0f, 1.0f, 1.0f};
			break;
		}
	}

	// プレイヤーの真上に配置
	const Vector3 pos = player.GetPosition();

	auto& spot = spotLights_[0];

	spot.position = {pos.x, pos.y + 8.0f, pos.z};

	spot.direction = {0.0f, -1.0f, 0.0f};

	spot.color = specialLightColor_;

	// 徐々にスポットライトを強くする
	spot.intensity = std::lerp(0.0f, 6.0f, specialLightT_);
}

void LightManager::ApplyLights() {

	auto* object3dCommon = Object3dCommon::GetInstance();

	// 元のライト設定をコピー
	auto directional = directionalLight_;

	// 必殺技中は通常の10%の明るさにする
	directional.intensity *= std::lerp(1.0f, 0.1f, specialLightT_);

	// ポイントライトもコピー
	auto points = pointLights_;

	// プレイヤー付近の青いライトを弱める
	points[2].intensity *= (1.0f - specialLightT_);

	object3dCommon->SetDirectionalLight(directional);

	object3dCommon->SetPointLights(points.data(), activePointLightCount_);

	object3dCommon->SetSpotLights(spotLights_.data(), activeSpotLightCount_);
}

void LightManager::DebugImGui() {
#ifdef USE_IMGUI
	if (!ImGui::Begin("SampleLight")) {
		ImGui::End();
		return;
	}

	if (ImGui::TreeNode("DirectionalLight")) {
		ImGui::ColorEdit4("LightColor", &directionalLight_.color.x);
		ImGui::DragFloat3("LightDirection", &directionalLight_.direction.x, 0.1f, -1.0f, 1.0f);
		ImGui::DragFloat("LightIntensity", &directionalLight_.intensity, 0.1f, 0.0f, 10.0f);
		ImGui::TreePop();
	}
	if (ImGui::TreeNode("PointLight")) {
		for (uint32_t index = 0; index < activePointLightCount_; ++index) {
			ImGui::PushID(static_cast<int>(index));
			if (ImGui::TreeNode("PointLight")) {
				ImGui::ColorEdit4("PointLightColor", &pointLights_[index].color.x);
				ImGui::DragFloat("PointLightIntensity", &pointLights_[index].intensity, 0.1f);
				ImGui::DragFloat3("PointLightPosition", &pointLights_[index].position.x, 0.1f);
				ImGui::DragFloat("PointLightRadius", &pointLights_[index].radius, 0.1f);
				ImGui::DragFloat("PointLightDecay", &pointLights_[index].decay, 0.1f);
				ImGui::TreePop();
			}
			ImGui::PopID();
		}
		ImGui::TreePop();
	}
	if (ImGui::TreeNode("SpotLight")) {
		ImGui::ColorEdit4("SpotLightColor", &spotLights_[0].color.x);
		ImGui::DragFloat("SpotLightIntensity", &spotLights_[0].intensity, 0.1f);
		ImGui::DragFloat3("SpotLightPosition", &spotLights_[0].position.x, 0.1f);
		ImGui::DragFloat3("SpotLightDirection", &spotLights_[0].direction.x, 0.1f);
		ImGui::DragFloat("SpotLightDistance", &spotLights_[0].distance, 0.1f);
		ImGui::DragFloat("SpotLightDecay", &spotLights_[0].decay, 0.1f);
		ImGui::DragFloat("SpotLightCosAngle", &spotLights_[0].cosAngle, 0.1f, 0.0f, 1.0f);
		ImGui::DragFloat("SpotLightCosFalloffStart", &spotLights_[0].cosFalloffStart, 0.1f, 0.0f, 1.0f);
		ImGui::TreePop();
	}
	ImGui::End();
#endif
}