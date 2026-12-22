#pragma once
#include "Object/Characters/Playable/Base/Equipment.h"
#include "Bag.h"
#include <optional>
#include <string>
#include <cstdint>
class EquipmentManager {
	//装備情報
	using EquipmentSlots = std::array<std::uint64_t,5>;
	//キャラクターごとの装備情報
	std::unordered_map<std::string, EquipmentSlots> equippedItems_;

	Bag& bag_;

	public:
	explicit EquipmentManager(Bag& bag) : bag_(bag) {}
	// 装備する
	bool Equip(const std::string& characterName,uint64_t equipmentID);
	//	装備を外す
	bool UnEquip(const std::string& characterName, EquipmentTypes equipmentType);
	//装備中のID取得
	uint64_t GetEquippedID(const std::string& characterName, EquipmentTypes equipmentType) const;
	// 全5部位の取得
	EquipmentSlots GetEquipmentItems(const std::string& characterName) const;
	//	装備中か確認
	bool isEquipped(uint64_t equipmentID) const;
	//誰が装備しているか取得
	std::optional<std::string> GetEquipmentOwner(uint64_t equipmentID)const ;
	bool RemoveEquipment(uint64_t equipmentID) const;
	bool TransferEquipment(const std::string& characterName, std::uint64_t equipmentID, const std::string& expectedOwner);

	int GetSetCount(const std::string& characterName, EquipmentName name) const;
	// 装備状態保存
	nlohmann::json ExportSaveData() const;

	// 装備状態復元
	bool ImportSaveData(const nlohmann::json& data);

	// 復元成功後に装備情報を交換
	void SwapEquipmentData(EquipmentManager& other) noexcept { equippedItems_.swap(other.equippedItems_); }
};
