#pragma once

#include "Inventory/Bag.h"
#include "Inventory/EquipmentManager.h"

class GameData {

private:
	// バッグ
	Bag bag_;

	// 装備管理
	EquipmentManager equipmentManager_;

	// 初期化済みか
	bool initialized_ = false;

	// コンストラクタ
	GameData();

	// コピー禁止
	GameData(const GameData&) = delete;
	GameData& operator=(const GameData&) = delete;

public:
	// インスタンス取得
	static GameData& GetInstance();

	// 初期化
	void Initialize();

	// バッグ取得
	const Bag& GetBag() const { return bag_; }

	// 装備管理取得
	EquipmentManager& GetEquipmentManager() { return equipmentManager_; }

	const EquipmentManager& GetEquipmentManager() const { return equipmentManager_; }

	// 装備追加
	std::uint64_t AddEquipment(BaseEquipment equipment);

	// 装備削除
	bool RemoveEquipment(std::uint64_t id);

	// 装備強化
	bool UpgradeEquipment(std::uint64_t id);

	// 装備ロック
	bool SetEquipmentLocked(std::uint64_t id, bool locked);
};