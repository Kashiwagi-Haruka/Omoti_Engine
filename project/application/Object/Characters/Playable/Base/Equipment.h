#pragma once
#include <array>
#include <numeric>
#include <nlohmann/json_fwd.hpp>
enum class EquipmentTypes{
	HEAD,//頭
	NECK,//首
	CHEST,//胸
	PANTS,//ズボン
	SHOES,//靴
};

enum class EquipUpParametersType {
	NONE,
	//HP実数値
	HPRealValue,
	//HPパーセント
	HPPercent,
	//攻撃実数値
	AttackRealValue,
	//攻撃パーセント
	AttackPercent,
	//防御実数値
	DefenseRealValue,
	//防御パーセント
	DefensePercent,
	// クリティカル率
	CriticalRate,
	// クリティカルダメージ
	CriticalDamage,
	// 属性親和度
	AttributeAffinity,

};

enum class EquipmentName {
	// 旅立ちの日
	TheDayofDeparture,
	// 科学者
	Scientist

};

struct EquipParameters{
	EquipUpParametersType parameter;
	float initialValue_{};
	std::array<float, 5> upGradeValue_{};
	int upGradeCount = 0;
	float GetTotalValue() const { return std::accumulate(upGradeValue_.begin(),upGradeValue_.end(),initialValue_); }
};

class BaseEquipment {

private:
	EquipmentTypes type_ = EquipmentTypes::HEAD;
	EquipmentName name_ = EquipmentName::TheDayofDeparture;

	int rarity_ = 3;
	int level_ = 0;
	int experience_ = 0;

	bool isLocked_ = false;

	EquipParameters mainParameter_{};
	std::array<EquipParameters, 4> subParameters_{};

	// 内部処理
	void AddSubParameter();
	void UpGradeSubParameter();

public:

	static constexpr int kMaxLevel = 20;

	int GetExperience() const { return experience_; }

	float GetMainGrowth() const {

		switch (mainParameter_.parameter) {

		case EquipUpParametersType::HPRealValue:
			return 100.0f;

		case EquipUpParametersType::AttackRealValue:
			return 5.0f;

		case EquipUpParametersType::DefenseRealValue:
			return 5.0f;

		case EquipUpParametersType::HPPercent:
		case EquipUpParametersType::AttackPercent:
		case EquipUpParametersType::DefensePercent:
			return 2.0f;

		case EquipUpParametersType::CriticalRate:
			return 1.0f;

		case EquipUpParametersType::CriticalDamage:
			return 2.0f;

		case EquipUpParametersType::AttributeAffinity:
			return 5.0f;

		default:
			return 0.0f;
		}
	}

	EquipParameters GetFinalMainParameter() const {

		EquipParameters result = mainParameter_;

		result.initialValue_ += GetMainGrowth() * static_cast<float>(level_);

		return result;
	}

	// 初期化
	void Initialize(EquipmentName name, EquipmentTypes type, EquipUpParametersType mainType, float mainValue);

	// 強化
	void UpGrade();

	// Getter
	int GetLevel() const { return level_; }

	int GetRarity() const { return rarity_; }

	bool IsLocked() const { return isLocked_; }

	EquipmentTypes GetType() const { return type_; }

	EquipmentName GetName() const { return name_; }

	const EquipParameters& GetMainParameters() const { return mainParameter_; }

	const std::array<EquipParameters, 4>& GetSubParameters() const { return subParameters_; }

	// ロック状態変更
	void SetLocked(bool locked) { isLocked_ = locked; }
	// セーブデータ出力
	nlohmann::json ExportSaveData() const;

	// セーブデータ復元
	bool ImportSaveData(const nlohmann::json& data);
};