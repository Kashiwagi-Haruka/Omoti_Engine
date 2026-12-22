#pragma once

#include "Inventory/Bag.h"
#include "Inventory/EquipmentManager.h"

class GameData {

private:
	Bag bag_;

	EquipmentManager equipmentManager_;

	// 初期化済み
	bool initialized_ = false;

	// セーブ要求
	bool saveDirty_ = false;

	// 読み込み失敗時の上書き防止
	bool saveBlocked_ = false;

	GameData();

	GameData(const GameData&) = delete;

	GameData& operator=(const GameData&) = delete;

	// 初回プレイ用データ
	void CreateInitialData();

	// ロード
	bool Load();

public:
	static GameData& GetInstance();

	void Initialize();

	const Bag& GetBag() const { return bag_; }

	EquipmentManager& GetEquipmentManager() { return equipmentManager_; }

	const EquipmentManager& GetEquipmentManager() const { return equipmentManager_; }

	std::uint64_t AddEquipment(BaseEquipment equipment);

	bool RemoveEquipment(std::uint64_t id);

	bool UpgradeEquipment(std::uint64_t id);

	bool SetEquipmentLocked(std::uint64_t id, bool locked);

	bool AddItem(ItemID id, int count);

	bool RemoveItem(ItemID id, int count);

	// セーブ要求
	void RequestSave() { saveDirty_ = true; }

	// 保存
	bool Save();

	bool IsSaveDirty() const { return saveDirty_; }

	bool IsSaveBlocked() const { return saveBlocked_; }
};