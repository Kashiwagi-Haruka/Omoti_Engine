#pragma once

#include "Object/Characters/Playable/Base/Equipment.h"

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

class Bag {

private:
	// 所持している装備
	std::unordered_map<std::uint64_t, BaseEquipment> equipments_;

	// 次に発行する装備ID
	std::uint64_t nextEquipmentId_ = 1;

public:
	// 装備を追加
	std::uint64_t AddEquipment(BaseEquipment equipment);

	// 装備を削除
	bool RemoveEquipment(std::uint64_t id);

	// 装備を取得
	const BaseEquipment* GetEquipment(std::uint64_t id) const;

	// 装備の所持確認
	bool HasEquipment(std::uint64_t id) const;

	// 装備の所持数を取得
	std::size_t GetEquipmentCount() const;

	// 全装備のID一覧を取得
	std::vector<std::uint64_t> GetEquipmentList() const;

	// 部位別の装備ID一覧を取得
	std::vector<std::uint64_t> GetEquipmentList(EquipmentTypes type) const;

	// 装備を強化
	bool UpgradeEquipment(std::uint64_t id);
};