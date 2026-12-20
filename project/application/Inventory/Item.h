#pragma once

#include <cstdint>
#include <string>

enum class ItemID : std::uint32_t {

	Potion = 1,

	EquipmentMaterial = 2,

	CharacterMaterial = 3,

	Coin = 4
};

class ItemDatabase {
public:
	static std::u32string GetName(ItemID id) {

		switch (id) {

		case ItemID::Potion:
			return U"回復薬";

		case ItemID::EquipmentMaterial:
			return U"装備強化素材";

		case ItemID::CharacterMaterial:
			return U"キャラクター経験値素材";

		case ItemID::Coin:
			return U"コイン";

		default:
			return U"不明";
		}
	}
};