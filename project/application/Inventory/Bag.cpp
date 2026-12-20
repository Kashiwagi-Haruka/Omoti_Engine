#include "Bag.h"

#include <algorithm>
#include <utility>

// 装備追加
std::uint64_t Bag::AddEquipment(BaseEquipment equipment) {

	// 発行するID
	const std::uint64_t id = nextEquipmentId_;

	if (id == 0) {
		return 0;
	}

	// バッグに登録
	auto result = equipments_.emplace(id, std::move(equipment));

	// 登録失敗
	if (!result.second) {
		return 0;
	}

	// 次のIDへ
	++nextEquipmentId_;

	return id;
}


// 装備削除
bool Bag::RemoveEquipment(std::uint64_t id) {

	auto it = equipments_.find(id);

	// 装備が存在しない
	if (it == equipments_.end()) {
		return false;
	}

	// ロックされている
	if (it->second.IsLocked()) {
		return false;
	}

	// 削除
	equipments_.erase(it);

	return true;
}


// 装備取得
const BaseEquipment* Bag::GetEquipment(std::uint64_t id) const {

	auto it = equipments_.find(id);

	if (it == equipments_.end()) {
		return nullptr;
	}

	return &it->second;
}

// 装備所持確認
bool Bag::HasEquipment(std::uint64_t id) const { return equipments_.contains(id); }


// 装備所持数
std::size_t Bag::GetEquipmentCount() const { return equipments_.size(); }


// 全装備一覧
std::vector<std::uint64_t> Bag::GetEquipmentList() const {

	std::vector<std::uint64_t> result;

	result.reserve(equipments_.size());

	for (const auto& [id, equipment] : equipments_) {

		result.push_back(id);
	}

	// ID順に並び替え
	std::sort(result.begin(), result.end());

	return result;
}


// 部位別装備一覧
std::vector<std::uint64_t> Bag::GetEquipmentList(EquipmentTypes type) const {

	std::vector<std::uint64_t> result;

	for (const auto& [id, equipment] : equipments_) {

		if (equipment.GetType() == type) {

			result.push_back(id);
		}
	}

	std::sort(result.begin(), result.end());

	return result;
}


// 装備強化
bool Bag::UpgradeEquipment(std::uint64_t id) {

	auto it = equipments_.find(id);

	if (it == equipments_.end()) {
		return false;
	}

	auto& equipment = it->second;

	// 強化前のレベル
	int beforeLevel = equipment.GetLevel();

	// 装備強化
	equipment.UpGrade();

	// レベルが上がったか確認
	return equipment.GetLevel() > beforeLevel;
}
bool Bag::SetEquipmentLocked(std::uint64_t id, bool locked) {

	auto it = equipments_.find(id);

	if (it == equipments_.end()) {
		return false;
	}

	it->second.SetLocked(locked);

	return true;
}

bool Bag::AddItem(ItemID id, int count) {

	if (count <= 0) {
		return false;
	}

	const int current = GetItemCount(id);

	if (count > (std::numeric_limits<int>::max)() - current) {
		return false;
	}

	items_[id] = current + count;

	return true;
}

bool Bag::RemoveItem(ItemID id, int count) {

	if (!HasItem(id, count)) {
		return false;
	}

	auto it = items_.find(id);

	it->second -= count;

	if (it->second == 0) {
		items_.erase(it);
	}

	return true;
}

bool Bag::HasItem(ItemID id, int count) const {

	if (count <= 0) {
		return false;
	}

	return GetItemCount(id) >= count;
}

int Bag::GetItemCount(ItemID id) const {

	const auto it = items_.find(id);

	if (it == items_.end()) {
		return 0;
	}

	return it->second;
}