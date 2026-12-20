#include "ParameterCalculator.h"
void ParameterCalculator::AddEquipmentParameter(EquipmentBonus& bonus, const EquipParameters& parameter) {
	float value = parameter.GetTotalValue();

	switch (parameter.parameter) {

	case EquipUpParametersType::HPRealValue:
		bonus.hpFlat += value;
		break;

	case EquipUpParametersType::HPPercent:
		bonus.hpPercent += value;
		break;

	case EquipUpParametersType::AttackRealValue:
		bonus.attackFlat += value;
		break;

	case EquipUpParametersType::AttackPercent:
		bonus.attackPercent += value;
		break;

	case EquipUpParametersType::DefenseRealValue:
		bonus.defenseFlat += value;
		break;

	case EquipUpParametersType::DefensePercent:
		bonus.defensePercent += value;
		break;

	case EquipUpParametersType::CriticalRate:
		bonus.criticalRate += value;
		break;

	case EquipUpParametersType::CriticalDamage:
		bonus.criticalDamage += value;
		break;

	case EquipUpParametersType::AttributeAffinity:
		bonus.attributeAffinity += value;
		break;

	default:
		break;
	}
}
EquipmentBonus ParameterCalculator::CalculateEquipmentBonus(const std::string& characterName, const EquipmentManager& equipmentManager, const Bag& bag) {

	EquipmentBonus bonus{};

	auto ids = equipmentManager.GetEquipmentItems(characterName);

	for (auto& id : ids) {
		if (id == 0) {
			continue;
		}
		auto equipment = bag.GetEquipment(id);

		// メインステータス
		AddEquipmentParameter(bonus, equipment->GetMainParameters());

		// サブステータス
		for (const auto& sub : equipment->GetSubParameters()) {

			AddEquipmentParameter(bonus, sub);
		}
		auto setBonus = EquipmentSetEffect::Calculate(characterName, equipmentManager, bag);
		bonus.hpPercent += setBonus.hpPercent;
		bonus.attackPercent += setBonus.attackPercent;
		bonus.defensePercent += setBonus.defensePercent;
		bonus.criticalRate += setBonus.criticalRate;
		bonus.criticalDamage += setBonus.criticalDamage;
		bonus.attributeAffinity += setBonus.attributeAffinity;
	}
	return bonus;
}