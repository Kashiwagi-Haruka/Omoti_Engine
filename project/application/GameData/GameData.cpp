#include "GameData.h"

#include <utility>

GameData::GameData() : equipmentManager_(bag_) {}

GameData& GameData::GetInstance() {

	static GameData instance;

	return instance;
}

void GameData::Initialize() {

	// 二重初期化防止
	if (initialized_) {
		return;
	}

	// テスト用装備
	for (int i = 0; i < 5; ++i) {

		BaseEquipment equipment;

		equipment.Initialize(EquipmentName::TheDayofDeparture, static_cast<EquipmentTypes>(i), EquipUpParametersType::AttackPercent, 10.0f);

		AddEquipment(equipment);
	}

	// 科学者シリーズ
	for (int i = 0; i < 5; ++i) {

		BaseEquipment equipment;

		equipment.Initialize(EquipmentName::Scientist, static_cast<EquipmentTypes>(i), EquipUpParametersType::HPPercent, 10.0f);

		AddEquipment(equipment);
	}

	initialized_ = true;
}

std::uint64_t GameData::AddEquipment(BaseEquipment equipment) { return bag_.AddEquipment(std::move(equipment)); }

bool GameData::RemoveEquipment(std::uint64_t id) { return equipmentManager_.RemoveEquipment(id); }

bool GameData::UpgradeEquipment(std::uint64_t id) { return bag_.UpgradeEquipment(id); }

bool GameData::SetEquipmentLocked(std::uint64_t id, bool locked) { return bag_.SetEquipmentLocked(id, locked); }