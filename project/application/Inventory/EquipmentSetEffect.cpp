#include "EquipmentSetEffect.h"

EquipmentSetEffect::EquipmentSetBonus EquipmentSetEffect::Calculate(const std::string& characterName, const EquipmentManager& equipmentManager, const Bag& bag) {

	EquipmentSetBonus bonus{};

	std::unordered_map<EquipmentName, int> setCounts;

	auto ids = equipmentManager.GetEquipmentItems(characterName);
	for (const auto& id : ids) {

		// 未装備ならスキップ
		if (id == 0) {
			continue;
		}

		// バッグから装備を取得
		const BaseEquipment* equipment = bag.GetEquipment(id);

		if (!equipment) {
			continue;
		}

		// 装備シリーズの個数を増やす
		++setCounts[equipment->GetName()];
	}
	
	
for (const auto& [name, count] : setCounts) {

		switch (name) {

		case EquipmentName::TheDayofDeparture:

			if (count >= 2) {
				bonus.attackPercent += 18.0f;
			}

			if (count >= 4) {
				bonus.criticalRate += 15.0f;
			}

			break;

		case EquipmentName::Scientist:

			if (count >= 2) {
				bonus.attributeAffinity += 80.0f;
			}

			if (count >= 4) {
				bonus.criticalDamage += 30.0f;
			}

			break;

		default:
			break;
		}
	}

	return bonus;
}