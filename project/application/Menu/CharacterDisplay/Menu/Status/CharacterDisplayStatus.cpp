#include "CharacterDisplayStatus.h"

#include "SpriteCommon.h"
#include "Text/FreeTypeManager/FreeTypeManager.h"

#include <cmath>
#include <iomanip>
#include <sstream>

namespace {

std::u32string ToText(float value, int precision = 0) {

	std::ostringstream stream;

	stream << std::fixed << std::setprecision(precision) << value;

	std::string str = stream.str();

	return std::u32string(str.begin(), str.end());
}
} // namespace

void CharacterDisplayStatus::Initialize() {

	const std::uint32_t fontHandle = FreeTypeManager::CreateFace("Resources/Font/irohakakuC-Bold.ttf", 0);

	FreeTypeManager::SetPixelSizes(fontHandle, 26, 26);

	for (std::size_t i = 0; i < parameterTexts_.size(); ++i) {

		auto& text = parameterTexts_[i];

		text.Initialize(fontHandle);

		text.SetSize({400.0f, 50.0f});

		text.SetPosition({850.0f, 180.0f + static_cast<float>(i) * 55.0f});

		text.SetAlign(TextAlign::Left);

		text.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

		text.SetString(U"");

		text.UpdateLayout(false);
	}
}

void CharacterDisplayStatus::SetParameter(const Parameter& parameter) {

	parameterTexts_[0].SetString(U"レベル  " + ToText(static_cast<float>(parameter.level)));

	parameterTexts_[1].SetString(U"HP  " + ToText(parameter.HP));

	parameterTexts_[2].SetString(U"攻撃力  " + ToText(parameter.Attack));

	parameterTexts_[3].SetString(U"防御力  " + ToText(parameter.Deffence));

	parameterTexts_[4].SetString(U"会心率  " + ToText(parameter.CriticalRate * 100.0f, 1) + U"%");

	parameterTexts_[5].SetString(U"会心ダメージ  " + ToText(parameter.CriticalDamage * 100.0f, 1) + U"%");

	parameterTexts_[6].SetString(U"属性親和度  " + ToText(parameter.AttributeAffinity));

	for (auto& text : parameterTexts_) {
		text.UpdateLayout(false);
	}
}

void CharacterDisplayStatus::Update() {

	for (auto& text : parameterTexts_) {
		text.Update(false);
	}
}

void CharacterDisplayStatus::Draw() {

	SpriteCommon::GetInstance()->DrawCommonFont();

	for (auto& text : parameterTexts_) {
		text.Draw();
	}
}