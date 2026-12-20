#pragma once
#include "CharacterParameters.h"
#include "Inventory/EquipmentManager.h"
#include "Inventory/EquipmentSetEffect.h"
#include "Inventory/Bag.h"
#include <string>
struct EquipmentBonus {

	// HP
	float hpFlat = 0.0f;
	float hpPercent = 0.0f;

	// 攻撃力
	float attackFlat = 0.0f;
	float attackPercent = 0.0f;

	// 防御力
	float defenseFlat = 0.0f;
	float defensePercent = 0.0f;

	// 会心
	float criticalRate = 0.0f;
	float criticalDamage = 0.0f;

	// 属性親和度
	float attributeAffinity = 0.0f;
};
class ParameterCalculator {

private:
	// 装備効果1個分を加算
	static void AddEquipmentParameter(EquipmentBonus& bonus, const EquipParameters& parameter);

public:
	// 全装備の補正値を集計
	static EquipmentBonus CalculateEquipmentBonus(const std::string& characterName, const EquipmentManager& equipmentManager, const Bag& bag);

	// キャラクターの最終能力値を計算
	static Parameter Calculate(const BaseParameter& base, const Parameter& original, const EquipmentBonus& bonus);
};
