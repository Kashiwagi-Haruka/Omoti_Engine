#pragma once
#include <array>
#include <numeric>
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

class BaseEquipment{
private:
	int ID_ = 1;
	EquipmentTypes type_ = EquipmentTypes::HEAD;
	EquipmentName name_ = EquipmentName::TheDayofDeparture;
	
	int rarity_ = 3;
	int level_ = 0;
	int experience_ = 0;
	bool isLocked_ = false;

	EquipParameters mainParameter_{};
	std::array<EquipParameters, 4> subParameters_{};


public:
	void Initialize(EquipUpParametersType mainType, float mainValue);
	void UpGrade();
	void AddSubParameter();
	void UpGradeSubParameter();
	std::uint64_t GetID() const { return ID_; }

	int GetLevel() const { return level_; }

	int GetRarity() const { return rarity_; }

	bool IsLocked() const { return isLocked_; }
	EquipmentTypes GetType() const { return type_; }
	EquipmentName GetName() const { return name_; }
	EquipParameters GetMainParameters() const { return mainParameter_; }
	std::array<EquipParameters,4> GetSubParameters() const { return subParameters_; }
	
};