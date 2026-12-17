#include "Equipment.h"
#include <vector>

namespace {
const std::array<EquipUpParametersType, 9> allTypes = {EquipUpParametersType::HPRealValue,   EquipUpParametersType::HPPercent,        EquipUpParametersType::AttackRealValue,
                                                       EquipUpParametersType::AttackPercent, EquipUpParametersType::DefenseRealValue, EquipUpParametersType::DefensePercent,
                                                       EquipUpParametersType::CriticalRate,  EquipUpParametersType::CriticalDamage,   EquipUpParametersType::AttributeAffinity};
};

void BaseEquipment::UpGrade(){

}
void BaseEquipment::AddSubParameter() { 
	int emptyIndex = -1;
	std::vector<EquipUpParametersType> candidates;
	int randomIndex = 0;
	EquipUpParametersType selectedType = EquipUpParametersType::NONE;
	float initialValue = 0.0f;
	for (int i = 0; i < static_cast<int>(subParameters_.size()); ++i) {
		if (subParameters_[i].parameter == EquipUpParametersType::NONE) {
			emptyIndex = i;
			break;
		}
		
	}
	if (emptyIndex == -1) {
		return;
	}
	for (const auto& type : allTypes) {
		if (type == mainParameter_.parameter) {
			continue;
		}
		bool isDuplicate = false;
		for (const auto& sub : subParameters_) {
			if (sub.parameter == type) {
				isDuplicate = true;
				break;
			}
			if (!isDuplicate) {
				candidates.push_back(type);
			}
		}
	}
	if (candidates.empty()) {
		return;
	}
}
void BaseEquipment::UpGradeSubParameter() {}