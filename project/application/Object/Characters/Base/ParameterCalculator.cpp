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
		if (!equipment) {
			continue;
		}
		// メインステータス
		AddEquipmentParameter(bonus, equipment->GetFinalMainParameter());

		// サブステータス
		for (const auto& sub : equipment->GetSubParameters()) {

			AddEquipmentParameter(bonus, sub);
		}

	}
	auto setBonus = EquipmentSetEffect::Calculate(characterName, equipmentManager, bag);
	bonus.hpPercent += setBonus.hpPercent;
	bonus.attackPercent += setBonus.attackPercent;
	bonus.defensePercent += setBonus.defensePercent;
	bonus.criticalRate += setBonus.criticalRate;
	bonus.criticalDamage += setBonus.criticalDamage;
	bonus.attributeAffinity += setBonus.attributeAffinity;
	return bonus;
}

Parameter ParameterCalculator::Calculate(const BaseParameter& base, const Parameter& original, const EquipmentBonus& bonus){

	Parameter result = original;

	result.Attack += base.Attack * (bonus.attackPercent / 100.0f) + bonus.attackFlat;
	result.Deffence += base.Deffence * (bonus.defensePercent / 100.0f) + bonus.defenseFlat;
	result.HP += base.HP * (bonus.hpPercent / 100.0f) + bonus.hpFlat;
	result.CriticalRate += bonus.criticalRate / 100.0f;
	result.CriticalDamage += bonus.criticalDamage / 100.0f;
	result.AttributeAffinity += bonus.attributeAffinity;


	return result;
}