#include "Option.h"
#include "Text/FreetypeManager/FreeTypeManager.h"
#include "SpriteCommon.h"
#include "PlayCommand/PlayCommand.h"
#include <array>
namespace{
static const int kMenuCount = 4;
constexpr std::array<Option::State, kMenuCount> stateActions = {Option::State::kMain, Option::State::kCamera, Option::State::kSound, Option::State::kView};

std::u32string menuStrings[kMenuCount] = {
    U"カメラ", U"サウンド", U"表示",U"戻る"};
}

Option::Option() {}
Option::~Option() {}

void Option::Initialize() {
	menuTexts_.clear();
	uint32_t fontHandle = FreeTypeManager::CreateFace("Resources/Font/JF-Dot-jiskan24-2000.ttf", 0);
	FreeTypeManager::SetPixelSizes(fontHandle, 48, 48);
	for (int i = 0; i < kMenuCount; ++i) {
		Text text;
		text.Initialize(fontHandle);
		text.SetSize({300.0f, 100.0f});
		text.SetString(menuStrings[i]);
		text.SetPosition({640.0f, 100.0f + i * 100.0f});
		text.SetAlign(TextAlign::Center);
		text.SetColor({0.0f, 0.0f, 0.0f, 1.0f});
		text.UpdateLayout(false);
		menuTexts_.push_back(text);
	}
	state_ = State::kMain;
}
void Option::Update() {

	switch (state_) {
	case Option::State::kMain:
		if (PlayCommand::GetInstance()->GetUpUI() && !PlayCommand::GetInstance()->GetDownUI()) {
			selectIndex_ = (selectIndex_ + kMenuCount - 1) % kMenuCount;
		} else if (PlayCommand::GetInstance()->GetDownUI() && !PlayCommand::GetInstance()->GetUpUI()) {
			selectIndex_ = (selectIndex_ + 1) % kMenuCount;
		}

		if (PlayCommand::GetInstance()->GetDESIDE()) {
			state_ = stateActions[selectIndex_];
		} else if (PlayCommand::GetInstance()->GetESCAPE()) {
			menu_ = Menu::kBACK;
		}
		break;
	case Option::State::kCamera:
		break;
	case Option::State::kSound:
		break;
	case Option::State::kView:
		break;
	default:
		break;
	}


	for (auto& menuText : menuTexts_) {
		menuText.Update();
	}
}
void Option::Draw() {
	SpriteCommon::GetInstance()->DrawCommonFont();
	for (auto& menuText : menuTexts_) {
		menuText.Draw();
	}
}