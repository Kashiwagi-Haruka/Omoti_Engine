#include "EquipmentManager.h"

bool EquipmentManager::Equip(const std::string& characterName, uint64_t equipmentID) { 
	if (bag_->GetEquipment(equipmentID)) {
		
	} else {
		return false;
	}
	return true;
}
bool EquipmentManager::UnEquip(const std::string& characterName, EquipmentTypes equipmentType) {

}
uint64_t EquipmentManager::GetEquippedID(const std::string& characterName, EquipmentTypes equipmentType) const {}
std::array<EquipmentTypes, 5> EquipmentManager::GetEquipmentItems(const std::string& characterName) const {}
bool EquipmentManager::isEquipped(uint64_t equipmentID) const {}
std::optional<std::string> EquipmentManager::GetEquipmentOwner(uint64_t equipmentID) {}