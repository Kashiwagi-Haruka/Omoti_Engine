#include "Option.h"
#include "Text/FreetypeManager/FreeTypeManager.h"
#include "SpriteCommon.h"
#include "PlayCommand/PlayCommand.h"
#include "Object/Load/Gameload.h"
#include <array>
namespace{
static const int kMenuCount = 4;
static const int kCameraMenuCount = 5;
constexpr std::array<Option::Menu, kMenuCount> menuActions = {Option::Menu::kCAMERA, Option::Menu::kSOUND, Option::Menu::kVIEW, Option::Menu::kBACK};

std::u32string menuStrings[kMenuCount] = {
    U"カメラ", U"サウンド", U"表示",U"戻る"};
std::u32string cameraMenuStrings[kCameraMenuCount] = {U"縦感度", U"横感度", U"上下反転", U"左右反転", U"戻る"};
}

Option::Option() { window_ = std::make_unique<Sprite>(); }
Option::~Option() {}

void Option::Initialize() {
	menuTexts_.clear();
	uint32_t fontHandle = FreeTypeManager::CreateFace("Resources/Font/JF-Dot-jiskan24-2000.ttf", 0);
	FreeTypeManager::SetPixelSizes(fontHandle, 42, 42);
	for (int i = 0; i < kMenuCount; ++i) {
		Text text;
		text.Initialize(fontHandle);
		text.SetSize({300.0f, 100.0f});
		text.SetString(menuStrings[i]);
		text.SetPosition({400.0f+i*menuOffset_.x, 270.0f + i * menuOffset_.y});
		text.SetAlign(TextAlign::Center);
		text.SetColor({0.0f, 0.0f, 0.0f, 1.0f});
		text.UpdateLayout(false);
		menuTexts_.push_back(text);
	}
	window_->Initialize(GameLoad::GetInstance()->GetTextureHandle("optionWindow"));
	window_->SetScale({1280.0f, 720.f});
	Open();
}
void Option::Open(){
	state_ = State::kMain;
	isEnd_ = false;
	selectIndex_ = 0;
	menu_ = Menu::kCAMERA;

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
			menu_ = menuActions[selectIndex_];
			switch (menu_) {
			case Option::Menu::kCAMERA:
				break;
			case Option::Menu::kSOUND:
				break;
			case Option::Menu::kVIEW:
				break;
			case Option::Menu::kBACK:
				isEnd_ = true;
				break;
			default:
				break;
			}
		}
		if (PlayCommand::GetInstance()->GetESCAPE()) {
			isEnd_ = true;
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

		menuText.SetColor({0.0f, 0.0f, 0.0f, 1.0f});
	}
	menuTexts_[selectIndex_].SetColor({1.0f, 1.0f, 1.0f, 1.0f});
	for (auto& menuText : menuTexts_) {
		
		menuText.Update();
	}
	window_->Update();
}
void Option::Draw() {
	SpriteCommon::GetInstance()->DrawCommon();
	window_->Draw();
	SpriteCommon::GetInstance()->DrawCommonFont();
	for (auto& menuText : menuTexts_) {
		menuText.Draw();
	}
}