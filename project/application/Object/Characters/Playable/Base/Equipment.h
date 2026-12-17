#pragma once
#include <array>
enum class EquipmentTypes{
	HEAD,//頭
	NECK,//首
	CHEST,//胸
	PANTS,//ズボン
	SHOES,//靴
};

enum class EquipUpParametersType{ 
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
	std::array<float, 5> upGradeValue_;
	int upGradeCount = 0;
};

class BaseEquipment{
private:
	EquipmentTypes type_ = EquipmentTypes::HEAD;
	EquipmentName name_ = EquipmentName::TheDayofDeparture;
	std::array<EquipParameters, 4> parameters_{};
	int ID_ = 1;

public:
	void UpGrade();
	int GetID() const { return ID_; }
	EquipmentTypes GetType() const { return type_; }
	EquipmentName GetName() const { return name_; }
	EquipParameters GetParameters() const { return parameters_; }
	float GetTotalValue() const { return parameters_; }
};