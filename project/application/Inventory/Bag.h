#pragma once

#include "Object/Characters/Playable/Base/Equipment.h"
#include "Item.h"
#include <limits>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

class Bag {

private:
	// 所持している装備
	std::unordered_map<std::uint64_t, BaseEquipment> equipments_;
	std::unordered_map<ItemID, int> items_;
	// 次に発行する装備ID
	std::uint64_t nextEquipmentId_ = 1;

public:
	// 装備追加
	std::uint64_t AddEquipment(BaseEquipment equipment);

	// 装備削除
	bool RemoveEquipment(std::uint64_t id);

	// 装備取得
	const BaseEquipment* GetEquipment(std::uint64_t id) const;

	// 所持確認
	bool HasEquipment(std::uint64_t id) const;

	// 所持数取得
	std::size_t GetEquipmentCount() const;

	// 全装備一覧
	std::vector<std::uint64_t> GetEquipmentList() const;

	// 部位別装備一覧
	std::vector<std::uint64_t> GetEquipmentList(EquipmentTypes type) const;

	// 装備強化
	bool UpgradeEquipment(std::uint64_t id);

	// ロック状態の変更
	bool SetEquipmentLocked(std::uint64_t id, bool locked);

	bool AddItem(ItemID id, int count);

	bool RemoveItem(ItemID id, int count);

	bool HasItem(ItemID id, int count = 1) const;

	int GetItemCount(ItemID id) const;

	const std::unordered_map<ItemID, int>& GetItems() const { return items_; }

// セーブ
	nlohmann::json ExportSaveData() const;

	// ロード
	bool ImportSaveData(const nlohmann::json& data);
};