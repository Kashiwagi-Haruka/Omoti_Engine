#pragma once

#include "Object/Characters/Base/CharacterParameters.h"
#include "Text/Text.h"

#include <array>
#include <string>

class CharacterDisplayStatus {

private:
	std::array<Text, 7> parameterTexts_;

public:
	void Initialize();

	void SetParameter(const Parameter& parameter);

	void Update();

	void Draw();
};