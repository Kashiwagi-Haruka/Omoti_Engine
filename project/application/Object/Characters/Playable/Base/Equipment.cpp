#include "Equipment.h"
#include "Engine/math/Random.h"
#include <nlohmann/json.hpp>
#include <cmath>
#include <array>
#include <vector>

namespace {

// 全てのサブパラメーター候補
constexpr std::array<EquipUpParametersType, 9> allTypes = {EquipUpParametersType::HPRealValue,   EquipUpParametersType::HPPercent,        EquipUpParametersType::AttackRealValue,
                                                           EquipUpParametersType::AttackPercent, EquipUpParametersType::DefenseRealValue, EquipUpParametersType::DefensePercent,
                                                           EquipUpParametersType::CriticalRate,  EquipUpParametersType::CriticalDamage,   EquipUpParametersType::AttributeAffinity};

// パラメーターの種類に応じて上昇量を抽選
float GetRandomValue(EquipUpParametersType type) {

	std::array<float, 4> values{};

	switch (type) {

	case EquipUpParametersType::HPRealValue:
		values = {209.0f, 239.0f, 269.0f, 299.0f};
		break;

	case EquipUpParametersType::HPPercent:
		values = {4.1f, 4.7f, 5.3f, 5.8f};
		break;

	case EquipUpParametersType::AttackRealValue:
		values = {14.0f, 16.0f, 18.0f, 20.0f};
		break;

	case EquipUpParametersType::AttackPercent:
		values = {4.1f, 4.7f, 5.3f, 5.8f};
		break;

	case EquipUpParametersType::DefenseRealValue:
		values = {16.0f, 19.0f, 21.0f, 23.0f};
		break;

	case EquipUpParametersType::DefensePercent:
		values = {5.1f, 5.8f, 6.6f, 7.3f};
		break;

	case EquipUpParametersType::CriticalRate:
		values = {2.7f, 3.1f, 3.5f, 3.9f};
		break;

	case EquipUpParametersType::CriticalDamage:
		values = {5.4f, 6.2f, 7.0f, 7.8f};
		break;

	case EquipUpParametersType::AttributeAffinity:
		values = {16.0f, 19.0f, 21.0f, 23.0f};
		break;

	default:
		return 0.0f;
	}

	// 4種類の候補から1つ選択
	int index = Random::RangeInt(0, static_cast<int>(values.size()) - 1);

	return values[index];
}

using Json = nlohmann::json;

// パラメーター保存
Json SaveParameter(const EquipParameters& parameter) {

	Json data;

	data["type"] = static_cast<int>(parameter.parameter);

	data["initialValue"] = parameter.initialValue_;

	data["upgradeValues"] = parameter.upGradeValue_;

	data["upgradeCount"] = parameter.upGradeCount;

	return data;
}

// パラメーター復元
bool LoadParameter(const Json& data, EquipParameters& parameter) {

	EquipParameters temp{};

	const int type = data.at("type").get<int>();

	if (type < 0 || type > 9) {
		return false;
	}

	temp.parameter = static_cast<EquipUpParametersType>(type);

	temp.initialValue_ = data.at("initialValue").get<float>();

	temp.upGradeCount = data.at("upgradeCount").get<int>();

	const auto& values = data.at("upgradeValues");

	if (!values.is_array() || values.size() != 5) {
		return false;
	}

	if (temp.upGradeCount < 0 || temp.upGradeCount > 5) {
		return false;
	}

	temp.upGradeValue_ = values.get<std::array<float, 5>>();

	if (!std::isfinite(temp.initialValue_) || temp.initialValue_ < 0.0f) {
		return false;
	}

	for (std::size_t i = 0; i < temp.upGradeValue_.size(); ++i) {

		const float value = temp.upGradeValue_[i];

		if (!std::isfinite(value) || value < 0.0f) {
			return false;
		}

		if (i >= static_cast<std::size_t>(temp.upGradeCount) && value != 0.0f) {
			return false;
		}
	}

	parameter = temp;

	return true;
}
} // namespace
nlohmann::json BaseEquipment::ExportSaveData() const {

	Json data;

	data["name"] = static_cast<int>(name_);

	data["type"] = static_cast<int>(type_);

	data["rarity"] = rarity_;

	data["level"] = level_;

	data["experience"] = experience_;

	data["locked"] = isLocked_;

	// メインステータス
	data["mainParameter"] = SaveParameter(mainParameter_);

	// サブステータス
	data["subParameters"] = Json::array();

	for (const auto& sub : subParameters_) {

		data["subParameters"].push_back(SaveParameter(sub));
	}

	return data;
}

bool BaseEquipment::ImportSaveData(const nlohmann::json& data) {

	try {

		BaseEquipment temp;

		const int name = data.at("name").get<int>();

		const int type = data.at("type").get<int>();

		if (name < 0 || name > 1 || type < 0 || type >= 5) {
			return false;
		}

		temp.name_ = static_cast<EquipmentName>(name);

		temp.type_ = static_cast<EquipmentTypes>(type);

		temp.rarity_ = data.at("rarity").get<int>();

		temp.level_ = data.at("level").get<int>();

		temp.experience_ = data.at("experience").get<int>();

		temp.isLocked_ = data.at("locked").get<bool>();

		if (temp.level_ < 0 || temp.level_ > kMaxLevel || temp.rarity_ < 1 || temp.rarity_ > 5 || temp.experience_ < 0) {
			return false;
		}

		// メインステータス復元
		if (!LoadParameter(data.at("mainParameter"), temp.mainParameter_)) {
			return false;
		}

		if (temp.mainParameter_.parameter == EquipUpParametersType::NONE) {
			return false;
		}

		// サブステータス復元
		const auto& subs = data.at("subParameters");

		if (!subs.is_array() || subs.size() != 4) {
			return false;
		}

		for (std::size_t i = 0; i < 4; ++i) {

			if (!LoadParameter(subs.at(i), temp.subParameters_[i])) {
				return false;
			}
		}

		// 全て成功したら反映
		*this = temp;

		return true;

	} catch (const nlohmann::json::exception&) {

		return false;
	}
}

void BaseEquipment::Initialize(EquipmentName name, EquipmentTypes type, EquipUpParametersType mainType, float mainValue) {

	level_ = 0;
	experience_ = 0;
	rarity_ = 5;
	isLocked_ = false;
	// 装備シリーズ設定
	name_ = name;
	//部位設定
	type_ = type;

	// パラメーターを初期化
	mainParameter_ = {};
	subParameters_ = {};

	// メインパラメーター設定
	mainParameter_.parameter = mainType;
	mainParameter_.initialValue_ = mainValue;

	// 初期サブパラメーター数
	int subCount = Random::Chance(20.0f) ? 4 : 3;

	// サブパラメーター生成
	for (int i = 0; i < subCount; ++i) {
		AddSubParameter();
	}
}
// 装備のレベルアップ
void BaseEquipment::UpGrade() {

if (level_ >= kMaxLevel) {
		return;
	}

	// レベルアップ
	++level_;

	// 4の倍数以外なら終了
	if (level_ % 4 != 0) {
		return;
	}

	// 空き枠を確認
	for (const auto& sub : subParameters_) {

		if (sub.parameter == EquipUpParametersType::NONE) {

			// 新しいサブパラメーターを追加
			AddSubParameter();
			return;
		}
	}

	// 全て埋まっていたら既存効果を強化
	UpGradeSubParameter();
}


// サブパラメーター追加
void BaseEquipment::AddSubParameter() {

	int emptyIndex = -1;

	std::vector<EquipUpParametersType> candidates;

	int randomIndex = 0;

	EquipUpParametersType selectedType = EquipUpParametersType::NONE;

	float initialValue = 0.0f;

	// 空き枠を探す
	for (int i = 0; i < static_cast<int>(subParameters_.size()); ++i) {

		if (subParameters_[i].parameter == EquipUpParametersType::NONE) {

			emptyIndex = i;
			break;
		}
	}

	// 空き枠が存在しない
	if (emptyIndex == -1) {
		return;
	}

	// 抽選候補を作成
	for (const auto& type : allTypes) {

		// メインパラメーターと同じなら除外
		if (type == mainParameter_.parameter) {
			continue;
		}

		bool isDuplicate = false;

		// サブパラメーターとの重複確認
		for (const auto& sub : subParameters_) {

			if (sub.parameter == type) {

				isDuplicate = true;
				break;
			}
		}

		// 重複していなければ候補に追加
		if (!isDuplicate) {
			candidates.push_back(type);
		}
	}

	// 候補がなければ終了
	if (candidates.empty()) {
		return;
	}

	// パラメーターの種類を抽選
	randomIndex = Random::RangeInt(0, static_cast<int>(candidates.size()) - 1);

	selectedType = candidates[randomIndex];

	// 初期値を抽選
	initialValue = GetRandomValue(selectedType);

	// 空き枠を初期化
	subParameters_[emptyIndex] = {};

	// 抽選結果を保存
	subParameters_[emptyIndex].parameter = selectedType;
	subParameters_[emptyIndex].initialValue_ = initialValue;
}


// サブパラメーター強化
void BaseEquipment::UpGradeSubParameter() {

	std::vector<int> candidates;

	// 強化可能なパラメーターを探す
	for (int i = 0; i < static_cast<int>(subParameters_.size()); ++i) {

		const auto& sub = subParameters_[i];

		// 空き枠は除外
		if (sub.parameter == EquipUpParametersType::NONE) {
			continue;
		}

		// 強化履歴が上限なら除外
		if (sub.upGradeCount >= static_cast<int>(sub.upGradeValue_.size())) {
			continue;
		}

		candidates.push_back(i);
	}

	if (candidates.empty()) {
		return;
	}

	// 強化対象を抽選
	int randomIndex = Random::RangeInt(0, static_cast<int>(candidates.size()) - 1);

	int selectedIndex = candidates[randomIndex];

	// 強化対象を参照で取得
	auto& selectedSub = subParameters_[selectedIndex];

	// 強化量を抽選
	float upgradeValue = GetRandomValue(selectedSub.parameter);

	// 強化履歴を保存
	selectedSub.upGradeValue_[selectedSub.upGradeCount] = upgradeValue;

	// 強化回数を増やす
	++selectedSub.upGradeCount;
}

