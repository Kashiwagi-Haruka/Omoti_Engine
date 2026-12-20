#pragma once
#include "Bag.h"
#include "EquipmentManager.h"
#include <string>
#include <unordered_map>
class EquipmentSetEffect {
public:
	struct EquipmentSetBonus {

		float hpPercent = 0.0f;
		float attackPercent = 0.0f;
		float defensePercent = 0.0f;

		float criticalRate = 0.0f;
		float criticalDamage = 0.0f;

		float attributeAffinity = 0.0f;
	};
	static EquipmentSetBonus Calculate(const std::string& characterName, const EquipmentManager& equipmentManager, const Bag& bag);

};
