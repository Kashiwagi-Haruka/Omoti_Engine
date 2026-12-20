#include "EquipmentSetEffect.h"

EquipmentSetEffect::EquipmentSetBonus EquipmentSetEffect::Calculate(const std::string& characterName, const EquipmentManager& equipmentManager, const Bag& bag) {

	EquipmentSetBonus bonus{};

	std::unordered_map<EquipmentName, int> setCounts;

	auto ids = equipmentManager.GetEquipmentItems(characterName);

	
	
	switch () {
	case EquipmentName::TheDayofDeparture:
		break;
	case EquipmentName::Scientist:
		break;
	default:
		break;
	}

	return bonus;
}