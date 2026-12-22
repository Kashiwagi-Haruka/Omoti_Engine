#include "EquipmentManager.h"
#include <utility>
#include <nlohmann/json.hpp>
#include <unordered_set>
bool EquipmentManager::Equip(const std::string& characterName, uint64_t equipmentID) { 
const BaseEquipment* equipment = bag_.GetEquipment(equipmentID);

	if (!equipment) {
		return false;
	}
	EquipmentTypes type = equipment->GetType();
	if (isEquipped(equipmentID)) {
		return false;
	}
	std::size_t index = static_cast<std::size_t>(type);
	auto& slots = equippedItems_[characterName];
	if (index >= slots.size()) {
		return false;
	}

	slots[index] = equipmentID;
	return true;
}
bool EquipmentManager::UnEquip(const std::string& characterName, EquipmentTypes equipmentType) { 
		// キャラクターを検索
	auto it = equippedItems_.find(characterName);
	// キャラクターの装備情報が存在しない場合
	if (it == equippedItems_.end()) {
		return 0;
	}
	// 装備部位を配列の添字に変換
	std::size_t index = static_cast<std::size_t>(equipmentType);

	// 配列の範囲外なら終了
	if (index >= it->second.size()) {
		return 0;
	}
	if (it->second[index] == 0) {
		return false;
	}
	it->second[index] = 0;

	return true; 
}
std::uint64_t EquipmentManager::GetEquippedID(const std::string& characterName, EquipmentTypes equipmentType) const {

	// キャラクターを検索
	auto it = equippedItems_.find(characterName);

	// キャラクターの装備情報が存在しない場合
	if (it == equippedItems_.end()) {
		return 0;
	}

	// 装備部位を配列の添字に変換
	std::size_t index = static_cast<std::size_t>(equipmentType);

	// 配列の範囲外なら終了
	if (index >= it->second.size()) {
		return 0;
	}

	// 装備IDを返す
	return it->second[index];
}
EquipmentManager::EquipmentSlots EquipmentManager::GetEquipmentItems(const std::string& characterName) const {
	// キャラクターを検索
	auto it = equippedItems_.find(characterName);

	// キャラクターの装備情報が存在しない場合
	if (it == equippedItems_.end()) {
		return {};
	}

	return it->second;
}
bool EquipmentManager::isEquipped(std::uint64_t equipmentID) const { return GetEquipmentOwner(equipmentID).has_value(); }
std::optional<std::string> EquipmentManager::GetEquipmentOwner(std::uint64_t equipmentID) const {

	// 0は未装備
	if (equipmentID == 0) {
		return std::nullopt;
	}

	// 全キャラクターを確認
	for (const auto& [characterName, slots] : equippedItems_) {

		// 全5部位を確認
		for (const auto& id : slots) {

			if (id == equipmentID) {
				return characterName;
			}
		}
	}

	return std::nullopt;
}
bool EquipmentManager::RemoveEquipment(uint64_t equipmentID)const{ 
    // 装備中なら削除できない
	if (isEquipped(equipmentID)) {
		return false;
	}

	// バッグから削除
	return bag_.RemoveEquipment(equipmentID);
}


bool EquipmentManager::TransferEquipment(const std::string& characterName, std::uint64_t equipmentID, const std::string& expectedOwner) {

	if (characterName.empty()) {
		return false;
	}

	const auto* equipment = bag_.GetEquipment(equipmentID);

	if (!equipment) {
		return false;
	}

	const auto owner = GetEquipmentOwner(equipmentID);

	if (!owner || *owner != expectedOwner || *owner == characterName) {
		return false;
	}

	const auto index = static_cast<std::size_t>(equipment->GetType());

	if (index >= EquipmentSlots{}.size()) {
		return false;
	}

	auto& destination = equippedItems_[characterName];

	auto& source = equippedItems_.at(*owner);

	if (source[index] != equipmentID) {
		return false;
	}

	std::swap(destination[index], source[index]);

	return true;
}

int EquipmentManager::GetSetCount(const std::string& characterName, EquipmentName name) const {

	int count = 0;

	const auto slots = GetEquipmentItems(characterName);

	for (const auto id : slots) {

		const auto* equipment = bag_.GetEquipment(id);

		if (!equipment) {
			continue;
		}

		if (equipment->GetName() == name) {
			++count;
		}
	}

	return count;
}
nlohmann::json EquipmentManager::ExportSaveData() const {

	nlohmann::json data = nlohmann::json::object();

	for (const auto& [name, slots] : equippedItems_) {

		data[name] = slots;
	}

	return data;
}

bool EquipmentManager::ImportSaveData(const nlohmann::json& data) {

	try {

		if (!data.is_object()) {
			return false;
		}

		decltype(equippedItems_) temp;

		std::unordered_set<std::uint64_t> usedIDs;

		for (const auto& [name, values] : data.items()) {

			if (name.empty() || !values.is_array() || values.size() != 5) {
				return false;
			}

			EquipmentSlots slots{};

			for (std::size_t i = 0; i < slots.size(); ++i) {

				if (!values.at(i).is_number_unsigned()) {
					return false;
				}

				const auto id = values.at(i).get<std::uint64_t>();

				// 未装備
				if (id == 0) {
					continue;
				}

				// バッグ内に存在するか
				const auto* equipment = bag_.GetEquipment(id);

				if (!equipment) {
					return false;
				}

				// 装備部位チェック
				if (static_cast<std::size_t>(equipment->GetType()) != i) {
					return false;
				}

				// 二重装備チェック
				if (!usedIDs.insert(id).second) {
					return false;
				}

				slots[i] = id;
			}

			temp.emplace(name, slots);
		}

		equippedItems_.swap(temp);

		return true;

	} catch (const nlohmann::json::exception&) {

		return false;
	}
}