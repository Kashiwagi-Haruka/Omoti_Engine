#define NOMINMAX
#include "CharacterScene.h"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <fstream>
#include <stdexcept>

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#endif

namespace {
using Json = nlohmann::json;

Json ReadJson(const std::filesystem::path& path) {
	std::ifstream stream(path);

	if (!stream) {
		throw std::runtime_error("Cannot open: " + path.string());
	}

	Json root;
	stream >> root;
	return root;
}

void WriteJson(const std::filesystem::path& path, const Json& root) {
	std::ofstream stream(path);

	if (!stream) {
		throw std::runtime_error("Cannot write: " + path.string());
	}

	stream << root.dump(2);
	stream.flush();

	if (!stream) {
		throw std::runtime_error("Write failed: " + path.string());
	}
}

void ValidateRoot(const Json& root) {
	for (const char* section : {"base", "baseLevelUp", "parameter"}) {
		if (!root.at(section).is_object()) {
			throw std::runtime_error(std::string("Invalid section: ") + section);
		}
	}

	for (const char* section : {"base", "baseLevelUp", "parameter"}) {
		for (const char* key : {"HP", "Attack", "Deffence"}) {
			root.at(section).at(key).get<float>();
		}
	}

	root.at("parameter").at("Level").get<int>();
	root.value("reinforcementAmount", 0);
}

#ifdef USE_IMGUI
bool EditFloat(Json& object, const char* key, float speed, float minimum, float maximum, float fallback = 0.0f) {
	float value = object.value(key, fallback);

	if (!ImGui::DragFloat(key, &value, speed, minimum, maximum)) {
		return false;
	}

	object[key] = std::clamp(value, minimum, maximum);
	return true;
}

bool EditBase(const char* label, Json& object) {
	ImGui::PushID(label);
	ImGui::SeparatorText(label);

	bool changed = false;
	changed |= EditFloat(object, "HP", 1.0f, 0.0f, 99999.0f);
	changed |= EditFloat(object, "Attack", 0.1f, 0.0f, 99999.0f);
	changed |= EditFloat(object, "Deffence", 0.1f, 0.0f, 99999.0f);

	ImGui::PopID();
	return changed;
}

bool EditRates(const char* label, Json& parameter) {
	if (!parameter.contains(label)) {
		return false;
	}

	Json& rates = parameter.at(label);

	if (!rates.is_array()) {
		throw std::runtime_error(std::string("Invalid array: ") + label);
	}

	ImGui::PushID(label);
	ImGui::SeparatorText(label);

	bool changed = false;

	for (std::size_t i = 0; i < rates.size(); ++i) {
		ImGui::PushID(static_cast<int>(i));

		float value = rates.at(i).get<float>();
		const std::string name = "Attribute " + std::to_string(i);

		if (ImGui::DragFloat(name.c_str(), &value, 0.01f)) {
			rates[i] = value;
			changed = true;
		}

		ImGui::PopID();
	}

	ImGui::PopID();
	return changed;
}

bool EditParameter(Json& parameter) {
	ImGui::PushID("LV1 Parameter");

	bool changed = EditBase("LV1 Parameter", parameter);

	changed |= EditFloat(parameter, "Speed", 0.01f, 0.0f, 100.0f);
	changed |= EditFloat(parameter, "CriticalRate", 0.001f, 0.0f, 1.0f);
	changed |= EditFloat(parameter, "CriticalDamage", 0.01f, 1.0f, 10.0f);
	changed |= EditFloat(parameter, "HealingEffect", 0.01f, 0.0f, 999.0f);
	changed |= EditFloat(parameter, "AttributeAffinity", 0.01f, 0.0f, 999.0f, 1.0f);

	changed |= EditRates("AttributeDamageRate", parameter);
	changed |= EditRates("AttributeResistanceRate", parameter);

	ImGui::PopID();
	return changed;
}

void ShowBase(const char* label, const Json& object) {
	ImGui::SeparatorText(label);

	for (const char* key : {"HP", "Attack", "Deffence"}) {
		ImGui::Text("%s: %.2f", key, object.at(key).get<float>());
	}
}
#endif
} // namespace
void CharacterScene::LoadStageEnemies() {
	try {
		stageEnemies_ = LoadStageEnemyLayout(kStage1EnemyPath);
		stageEnemiesLoaded_ = true;
		stageEnemyStatus_ = "Loaded Stage 1 enemies.";
	} catch (const std::exception& error) {
		stageEnemyStatus_ = error.what();
	}
}

void CharacterScene::LoadBrainStealer(){ 
	if (BrainStealer::LoadParameter(brainStealer_.commonParameter, brainStealer_.specific,brainStealer_.status)) {
		brainStealer_.loaded = true;
		brainStealer_.dirty = false;
		brainStealer_.status = "Loaded BrainStealer parameters.";
	}
}

void CharacterScene::DrawStageEnemyEditor() {
#ifdef USE_IMGUI
	if (!ImGui::Begin("Stage 1 Enemies")) {
		ImGui::End();
		return;
	}

	if (ImGui::Button("Reload JSON")) {
		LoadStageEnemies();
	}

	if (stageEnemiesLoaded_) {
		ImGui::SameLine();
		if (ImGui::Button("Save JSON")) {
			try {
				SaveStageEnemyLayout(kStage1EnemyPath, stageEnemies_);
				stageEnemyStatus_ = "Saved Stage 1 enemies.";
			} catch (const std::exception& error) {
				stageEnemyStatus_ = error.what();
			}
		}

		static constexpr const char* phases[] = {
		    "Phase 1", "Phase 2", "Phase 3", "Phase 4", "Phase 5",
		};
		static constexpr const char* types[] = {"Switch", "BrainStealer"};

		ImGui::Combo("Phase", &selectedEnemyPhase_, phases, IM_ARRAYSIZE(phases));
		auto& spawns = stageEnemies_.at(static_cast<std::size_t>(selectedEnemyPhase_));

		if (ImGui::Button("Add enemy")) {
			spawns.push_back({
			    EnemyType::Switch, {-38.0f, 1.5f, -56.0f}
            });
		}
		ImGui::SameLine();
		ImGui::Text("Enemies: %zu", spawns.size());

		auto removedIndex = spawns.size();
		for (std::size_t index = 0; index < spawns.size(); ++index) {
			ImGui::PushID(static_cast<int>(index));

			auto& spawn = spawns[index];
			int typeIndex = spawn.type == EnemyType::Switch ? 0 : 1;
			if (ImGui::Combo("Type", &typeIndex, types, IM_ARRAYSIZE(types))) {
				spawn.type = typeIndex == 0 ? EnemyType::Switch : EnemyType::BrainStealer;
			}

			float position[] = {
			    spawn.position.x,
			    spawn.position.y,
			    spawn.position.z,
			};
			if (ImGui::DragFloat3("Position (X, Y, Z)", position, 0.1f)) {
				spawn.position = {position[0], position[1], position[2]};
			}

			if (ImGui::Button("Remove enemy")) {
				removedIndex = index;
			}

			ImGui::Separator();
			ImGui::PopID();
		}

		if (removedIndex < spawns.size()) {
			spawns.erase(spawns.begin() + static_cast<std::ptrdiff_t>(removedIndex));
		}
	}

	ImGui::TextWrapped("%s", stageEnemyStatus_.c_str());
	ImGui::End();
#endif
}
void CharacterScene::SaveBrainStealer() {
	// 読み込みが完了していなければ保存しない
	if (!brainStealer_.loaded) {
		return;
	}

	// パラメーターの保存
	if (BrainStealer::SaveParameter(brainStealer_.commonParameter, brainStealer_.specific, brainStealer_.status)) {

		brainStealer_.dirty = false;
		brainStealer_.status = "Saved BrainStealer parameters.";
	}
}
void CharacterScene::DrawBrainStealerEditor() {
#ifdef USE_IMGUI

	if (!ImGui::Begin("BrainStealer Editor")) {
		ImGui::End();
		return;
	}

	// 各パラメーターの参照を取得
	auto& data = brainStealer_;
	auto& common = data.commonParameter;
	auto& base = common.baseParameter;
	auto& param = common.parameter;
	auto& specific = data.specific;

	bool changed = false;

	// パラメーターの再読み込み
	if (ImGui::Button("Reload JSON")) {
		if (data.dirty) {
			ImGui::OpenPopup("Discard Changes?");
		} else {
			LoadBrainStealer();
		}
	}

	ImGui::SameLine();

	// 読み込みが完了するまで保存ボタンを無効化
	ImGui::BeginDisabled(!data.loaded);

	if (ImGui::Button("Save JSON")) {
		SaveBrainStealer();
	}

	ImGui::EndDisabled();

	// 未保存の変更がある場合は確認画面を表示
	if (ImGui::BeginPopupModal("Discard Changes?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {

		ImGui::Text("Discard unsaved changes?");
		ImGui::Separator();

		if (ImGui::Button("Reload")) {
			LoadBrainStealer();
			ImGui::CloseCurrentPopup();
		}

		ImGui::SameLine();

		if (ImGui::Button("Cancel")) {
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}

	ImGui::Separator();

	if (data.loaded) {

		// モデル情報の表示とスケールの編集
		if (ImGui::CollapsingHeader("Model")) {

			ImGui::Text("Model Name : %s", common.modelName.c_str());

			float scale[3] = {common.scale.x, common.scale.y, common.scale.z};

			if (ImGui::DragFloat3("Scale", scale, 0.01f)) {
				common.scale.x = scale[0];
				common.scale.y = scale[1];
				common.scale.z = scale[2];

				changed = true;
			}
		}

		// 基礎ステータスの編集
		if (ImGui::CollapsingHeader("Base Parameter")) {

			ImGui::PushID("BaseParameter");

			changed |= ImGui::DragFloat("HP", &base.HP, 1.0f);
			changed |= ImGui::DragFloat("Attack", &base.Attack, 0.1f);
			changed |= ImGui::DragFloat("Defence", &base.Deffence, 0.1f);

			ImGui::PopID();
		}

		// 戦闘ステータスの編集
		if (ImGui::CollapsingHeader("Parameter", ImGuiTreeNodeFlags_DefaultOpen)) {

			ImGui::PushID("Parameter");

			changed |= ImGui::DragInt("Level", &param.level, 1.0f);
			changed |= ImGui::DragFloat("HP", &param.HP, 1.0f, 1.0f, 999999.0f);
			changed |= ImGui::DragFloat("Attack", &param.Attack, 0.1f);
			changed |= ImGui::DragFloat("Defence", &param.Deffence, 0.1f);
			changed |= ImGui::DragFloat("Speed", &param.Speed, 0.01f);

			ImGui::Separator();

			changed |= ImGui::DragFloat("Critical Rate", &param.CriticalRate, 0.001f, 0.0f, 1.0f);
			changed |= ImGui::DragFloat("Critical Damage", &param.CriticalDamage, 0.01f);
			changed |= ImGui::DragFloat("Healing Effect", &param.HealingEffect, 0.01f);
			changed |= ImGui::DragFloat("Attribute Affinity", &param.AttributeAffinity, 0.01f);

			ImGui::PopID();
		}

		// 属性の表示名
		static constexpr const char* attributeNames[] = {"None", "Fire", "Ice", "Wind", "Thunder", "Imaginary", "Quantum"};

		// 属性数と表示名の数が一致しているか確認
		static_assert(IM_ARRAYSIZE(attributeNames) == static_cast<std::size_t>(Attribute::MAXATTRIBUTE));

		// 属性ごとの数値を編集する共通処理
		auto editAttribute = [&](const char* label, auto& rates) {
			if (!ImGui::CollapsingHeader(label)) {
				return;
			}

			ImGui::PushID(label);

			for (std::size_t i = 0; i < rates.size(); ++i) {

				ImGui::PushID(static_cast<int>(i));

				changed |= ImGui::DragFloat(attributeNames[i], &rates[i], 0.01f);

				ImGui::PopID();
			}

			ImGui::PopID();
		};

		// 属性ダメージ倍率の編集
		editAttribute("Attribute Damage Rate", param.AttributeDamageRate);

		// 属性耐性倍率の編集
		editAttribute("Attribute Resistance Rate", param.AttributeResistanceRate);

		// 敵の行動パラメーターの編集
		if (ImGui::CollapsingHeader("Behavior", ImGuiTreeNodeFlags_DefaultOpen)) {

			changed |= ImGui::DragFloat("Player Chase Range", &specific.playerChaseRange, 0.1f);
			changed |= ImGui::DragFloat("Attack Range", &specific.attackRange, 0.1f);
			changed |= ImGui::DragFloat("Attack Cooldown", &specific.attackCooldown, 0.01f);
		}

		// 被ダメージ時のリアクションの編集
		if (ImGui::CollapsingHeader("Damage Reaction")) {

			changed |= ImGui::DragFloat("Stun Duration", &common.stunDuration, 0.01f);
			changed |= ImGui::DragFloat("Damage Invincible Duration", &common.damageInvincibleDuration, 0.01f);

			ImGui::Separator();

			changed |= ImGui::DragFloat("BackStep Distance", &common.backStepDistance, 0.1f);
			changed |= ImGui::DragFloat("BackStep Duration", &common.backStepDuration, 0.01f);
		}

		// 死亡演出の編集
		if (ImGui::CollapsingHeader("Death")) {

			changed |= ImGui::DragFloat("Death Duration", &common.deathDuration, 0.01f);
			changed |= ImGui::DragFloat("Death Rotate Z", &common.deathRotateZ, 0.01f);
		}

		// 変更があった場合は未保存状態にする
		if (changed) {
			data.dirty = true;
			data.status = "Parameters modified.";
		}
	}

	ImGui::Separator();

	// 未保存の変更がある場合は警告を表示
	if (data.dirty) {
		ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "Unsaved Changes");
	}

	// 読み込みや保存の結果を表示
	ImGui::TextWrapped("%s", data.status.c_str());

	ImGui::End();

#endif
}

void CharacterScene::Initialize() {
	// エディターの再生開始でも Initialize が呼ばれる。
	// 同じインスタンス内の未保存データは維持する。
	if (initialized_) {
		return;
	}

	const std::array<const char*, 4> names = {"Arte", "Sizuku", "Yuzuki", "Mei"};

	for (std::size_t i = 0; i < characters_.size(); ++i) {
		characters_[i].name = names[i];
		Load(characters_[i]);
	}
	LoadStageEnemies();
	LoadBrainStealer();
	selectedIndex_ = 0;
	initialized_ = true;
}

void CharacterScene::Update() {
	// データ編集専用シーンなので、ゲーム更新は行わない。
}

void CharacterScene::Draw() {
	// ImGui は DrawEditorUI から構築する。
}

void CharacterScene::Finalize() {
	// 自動保存は行わない。
	// シーンを離れるときは Save を押してから切り替える。
}

void CharacterScene::Load(CharacterData& data) {
	try {
		const std::filesystem::path directory = std::filesystem::path("Resources/JSON/Character") / data.name;

		// 両方の読み込みが成功してから編集データへ反映する。
		Json lv1 = ReadJson(directory / "lv1_parameters.json");
		Json current = ReadJson(directory / "current_parameters.json");

		ValidateRoot(lv1);
		ValidateRoot(current);

		data.lv1 = std::move(lv1);
		data.current = std::move(current);
		data.loaded = true;
		data.dirty = false;

		status_ = "Loaded: " + data.name;
	} catch (const std::exception& error) {
		status_ = error.what();
	}
}

void CharacterScene::Recalculate(CharacterData& data) {
	const int level = std::clamp(data.current.at("parameter").at("Level").get<int>(), 1, 100);

	const float offset = static_cast<float>(level - 1);
	const Json& increase = data.lv1.at("baseLevelUp");

	// 現在値は LV1 の能力を基に計算する。
	Json parameter = data.lv1.at("parameter");
	parameter["Level"] = level;

	for (const char* key : {"HP", "Attack", "Deffence"}) {
		const float growth = increase.at(key).get<float>() * offset;

		data.current["base"][key] = data.lv1.at("base").at(key).get<float>() + growth;

		parameter[key] = data.lv1.at("parameter").at(key).get<float>() + growth;
	}

	data.current["parameter"] = std::move(parameter);
	data.current["baseLevelUp"] = increase;
}

void CharacterScene::Save(CharacterData& data) {
	if (!data.loaded) {
		return;
	}

	try {
		const std::filesystem::path directory = std::filesystem::path("Resources/JSON/Character") / data.name;

		// 既存形式に合わせ、強化回数は両方のファイルへ保存する。
		data.lv1["reinforcementAmount"] = data.current.value("reinforcementAmount", 0);

		WriteJson(directory / "lv1_parameters.json", data.lv1);
		WriteJson(directory / "current_parameters.json", data.current);

		data.dirty = false;
		status_ = "Saved: " + data.name;
	} catch (const std::exception& error) {
		status_ = error.what();
	}
}

void CharacterScene::DrawEditorUI() {
#ifdef USE_IMGUI
	DrawStageEnemyEditor();
	// BrainStealerのパラメーター編集
	DrawBrainStealerEditor();
	if (!ImGui::Begin("Character Parameters")) {
		ImGui::End();
		return;
	}

	ImGui::TextUnformatted("Save changes before switching scenes.");

	for (std::size_t i = 0; i < characters_.size(); ++i) {
		if (i != 0) {
			ImGui::SameLine();
		}

		const CharacterData& character = characters_[i];
		const std::string label = character.name + (character.dirty ? " *" : "");

		if (ImGui::Selectable(label.c_str(), selectedIndex_ == i, 0, ImVec2(90.0f, 0.0f))) {
			selectedIndex_ = i;
		}
	}

	CharacterData& data = characters_[selectedIndex_];

	if (data.loaded) {
		try {
			bool changed = false;

			changed |= EditBase("LV1 Base", data.lv1.at("base"));
			changed |= EditBase("Increase Per Level", data.lv1.at("baseLevelUp"));
			changed |= EditParameter(data.lv1.at("parameter"));

			ImGui::SeparatorText("Current");

			int level = data.current.at("parameter").at("Level").get<int>();

			if (ImGui::DragInt("Level", &level, 1.0f, 1, 100)) {
				data.current["parameter"]["Level"] = std::clamp(level, 1, 100);
				changed = true;
			}

			int reinforcement = data.current.value("reinforcementAmount", 0);

			if (ImGui::DragInt("Reinforcement Amount", &reinforcement, 1.0f, 0, 6)) {
				data.current["reinforcementAmount"] = std::clamp(reinforcement, 0, 6);
				changed = true;
			}

			// 編集があったときだけ再計算する。
			// 読み込んだ現在値を、表示だけで上書きしない。
			if (changed) {
				data.dirty = true;
				Recalculate(data);
			}

			ShowBase("Current Base", data.current.at("base"));
			ShowBase("Current Parameter", data.current.at("parameter"));

			if (ImGui::Button("Save Character Json")) {
				Save(data);
			}
		} catch (const std::exception& error) {
			status_ = error.what();
		}
	} else {
		ImGui::TextUnformatted("Character data could not be loaded.");

		if (ImGui::Button("Retry Load")) {
			Load(data);
		}
	}

	if (!status_.empty()) {
		ImGui::Separator();
		ImGui::TextWrapped("%s", status_.c_str());
	}

	ImGui::End();
#endif
}