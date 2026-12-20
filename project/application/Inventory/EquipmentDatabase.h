#pragma once

#include "Object/Characters/Playable/Base/Equipment.h"

#include <array>
#include <iomanip>
#include <sstream>
#include <string>

class EquipmentDatabase {
public:
	static std::u32string GetName(EquipmentName name) {

		switch (name) {
		case EquipmentName::TheDayofDeparture:
			return U"旅立ちの日";

		case EquipmentName::Scientist:
			return U"科学者";

		default:
			return U"不明";
		}
	}

	static std::u32string GetTypeName(EquipmentTypes type) {

		switch (type) {
		case EquipmentTypes::HEAD:
			return U"頭";

		case EquipmentTypes::NECK:
			return U"首";

		case EquipmentTypes::CHEST:
			return U"胸";

		case EquipmentTypes::PANTS:
			return U"脚";

		case EquipmentTypes::SHOES:
			return U"靴";

		default:
			return U"不明";
		}
	}

	static std::u32string GetParameterName(EquipUpParametersType type) {

		switch (type) {

		case EquipUpParametersType::HPRealValue:
		case EquipUpParametersType::HPPercent:
			return U"HP";

		case EquipUpParametersType::AttackRealValue:
		case EquipUpParametersType::AttackPercent:
			return U"攻撃力";

		case EquipUpParametersType::DefenseRealValue:
		case EquipUpParametersType::DefensePercent:
			return U"防御力";

		case EquipUpParametersType::CriticalRate:
			return U"会心率";

		case EquipUpParametersType::CriticalDamage:
			return U"会心ダメージ";

		case EquipUpParametersType::AttributeAffinity:
			return U"属性親和度";

		default:
			return U"";
		}
	}

	static bool IsPercent(EquipUpParametersType type) {

		switch (type) {

		case EquipUpParametersType::HPPercent:
		case EquipUpParametersType::AttackPercent:
		case EquipUpParametersType::DefensePercent:
		case EquipUpParametersType::CriticalRate:
		case EquipUpParametersType::CriticalDamage:
			return true;

		default:
			return false;
		}
	}

	static std::u32string ToText(float value, int precision = 0) {

		std::ostringstream stream;

		stream << std::fixed << std::setprecision(precision) << value;

		const auto str = stream.str();

		return std::u32string(str.begin(), str.end());
	}

	static std::u32string ToText(const std::string& value) {

		// 内部キャラクター名などASCII用
		return std::u32string(value.begin(), value.end());
	}

	static std::u32string GetParameterText(const EquipParameters& parameter) {

		if (parameter.parameter == EquipUpParametersType::NONE) {
			return U"";
		}

		const bool percent = IsPercent(parameter.parameter);

		return GetParameterName(parameter.parameter) + U"  +" + ToText(parameter.GetTotalValue(), percent ? 1 : 0) + (percent ? U"%" : U"");
	}

	static std::u32string GetSetDescription(EquipmentName name, int count) {

		switch (name) {

		case EquipmentName::TheDayofDeparture:

			if (count == 2) {
				return U"2セット 攻撃力+18%";
			}

			if (count == 4) {
				return U"4セット 会心率+15%";
			}

			break;

		case EquipmentName::Scientist:

			if (count == 2) {
				return U"2セット 属性親和度+80";
			}

			if (count == 4) {
				return U"4セット 会心ダメージ+30%";
			}

			break;
		}

		return U"";
	}
};