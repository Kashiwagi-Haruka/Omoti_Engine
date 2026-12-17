#pragma once
#include "Object/Characters/Playable/Base/Equipment.h"
#include <unordered_map>
#include <cstdint>
class Bag {

	private:
	std::unordered_map<std::uint64_t,BaseEquipment> equipments_;
	std::int64_t nextEquipmentId_;

	public:
	void AddEquipment();
	void RemoveEquipment();
	BaseEquipment GetEquipment();

};
