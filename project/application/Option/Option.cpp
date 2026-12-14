#include "Option.h"
#include "Text/FreetypeManager/FreeTypeManager.h"
#include "SpriteCommon.h"
#include "PlayCommand/PlayCommand.h"
#include "Object/Load/Gameload.h"
#include "Input.h"
#include "TextureManager.h"
#include <string>
#include <algorithm>
#include <cmath>
#include <array>
namespace{
static const int kMenuCount = 4;
static const int kCameraMenuCount = 5;
constexpr std::array<Option::Menu, kMenuCount> menuActions = {Option::Menu::kCAMERA, Option::Menu::kSOUND, Option::Menu::kVIEW, Option::Menu::kBACK};

std::u32string menuStrings[kMenuCount] = {
    U"カメラ", U"サウンド", U"表示",U"戻る"};
std::u32string cameraMenuStrings[kCameraMenuCount] = {U"縦感度", U"横感度", U"上下反転", U"左右反転", U"戻る"};
}

Option::Option() {
	window_ = std::make_unique<Sprite>();
	selectFrame_ = std::make_unique<Sprite>();

	verticalButton_ = std::make_unique<Sprite>();
	horizontalButton_ = std::make_unique<Sprite>();
}
Option::~Option() {}

void Option::Initialize() {
	menuTexts_.clear();
	cameraMenuTexts_.clear();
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
	for (int i = 0; i < kCameraMenuCount; ++i) {
		Text text;
		text.Initialize(fontHandle);
		text.SetSize({300.0f, 100.0f});
		text.SetString(cameraMenuStrings[i]);
		text.SetPosition({400.0f + i * menuOffset_.x, 270.0f + i * menuOffset_.y});
		text.SetAlign(TextAlign::Center);
		text.SetColor({1.0f, 1.0f, 1.0f, 1.0f});
		text.UpdateLayout(false);
		cameraMenuTexts_.push_back(text);
	}
	window_->Initialize(GameLoad::GetInstance()->GetTextureHandle("optionWindow"));
	window_->SetScale({1280.0f, 720.f});
	selectFrame_->Initialize(GameLoad::GetInstance()->GetTextureHandle("optionFrame"));

	selectFrame_->SetScale({1280.0f, 720.0f});
	selectFrame_->SetPosition({0.0f, 0.0f});
	uint32_t buttonHandle = GameLoad::GetInstance()->GetTextureHandle("optionONOFF");

	verticalButton_->Initialize(buttonHandle);
	horizontalButton_->Initialize(buttonHandle);

	verticalButton_->SetAnchorPoint({0.5f, 0.5f});
	horizontalButton_->SetAnchorPoint({0.5f, 0.5f});

	verticalButton_->SetScale(buttonSize_);
	horizontalButton_->SetScale(buttonSize_);
	for (Text* text : {&verticalValue_, &horizontalValue_}) {
		text->Initialize(fontHandle);
		text->SetSize({200.0f, 100.0f});
		text->SetAlign(TextAlign::Center);
		text->SetColor({1.0f, 1.0f, 1.0f, 1.0f});
	}
	Open();
}
void Option::Open(){
	state_ = State::kMain;
	isEnd_ = false;
	selectIndex_ = 0;
	menu_ = Menu::kCAMERA;

}
void Option::UpdateCameraSettings() {
	auto* input = Input::GetInstance();

	bool left = input->TriggerKey(DIK_LEFT) || input->TriggerKey(DIK_A);

	bool right = input->TriggerKey(DIK_RIGHT) || input->TriggerKey(DIK_D);

	if (left == right) {
		return;
	}

	if (std::abs(scrollIndex_ - selectIndex_) > 0.1f) {
		return;
	}

	int amount = right ? 5 : -5;

	switch (selectIndex_) {
	case 0:
		CameraSettings::verticalSensitivity = std::clamp(CameraSettings::verticalSensitivity + amount, 5, 100);
		break;

	case 1:
		CameraSettings::horizontalSensitivity = std::clamp(CameraSettings::horizontalSensitivity + amount, 5, 100);
		break;

	case 2:
		CameraSettings::invertVertical = !CameraSettings::invertVertical;
		break;

	case 3:
		CameraSettings::invertHorizontal = !CameraSettings::invertHorizontal;
		break;

	default:
		break;
	}
}
void Option::UpdateCameraUI() {
	auto handle = GameLoad::GetInstance()->GetTextureHandle("optionONOFF");

	const auto& meta = TextureManager::GetInstance()->GetMetaData(handle);

	float width = static_cast<float>(meta.width) * 0.5f;
	float height = static_cast<float>(meta.height);

	auto updateButton = [&](Sprite* button, int index, bool enabled) {
		float offset = static_cast<float>(index) - scrollIndex_;

		button->SetPosition({buttonBasePos_.x, buttonBasePos_.y + offset * menuOffset_.y});

		if (width > 0.0f && height > 0.0f) {
			button->SetTextureRange({enabled ? 0.0f : width, 0.0f}, {width, height});
		}

		button->Update();
	};

	updateButton(verticalButton_.get(), 2, CameraSettings::invertVertical);

	updateButton(horizontalButton_.get(), 3, CameraSettings::invertHorizontal);

	auto updateValue = [&](Text& text, int index, int value) {
		float offset = static_cast<float>(index) - scrollIndex_;

		std::string str = std::to_string(value);

		text.SetString(std::u32string(str.begin(), str.end()));

		text.SetPosition({buttonBasePos_.x, buttonBasePos_.y + offset * menuOffset_.y});

		text.UpdateLayout(false);
		text.Update(false);
	};

	updateValue(verticalValue_, 0, CameraSettings::verticalSensitivity);

	updateValue(horizontalValue_, 1, CameraSettings::horizontalSensitivity);

	selectFrame_->Update();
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
				state_ = State::kCamera;
				selectIndex_ = 0;
				scrollIndex_ = 0.0f;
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
		for (auto& menuText : menuTexts_) {

			menuText.SetColor({0.0f, 0.0f, 0.0f, 1.0f});
		}
		menuTexts_[selectIndex_].SetColor({1.0f, 1.0f, 1.0f, 1.0f});
		for (auto& menuText : menuTexts_) {

			menuText.Update();
		}
		break;
	case Option::State::kCamera: {
		auto* command = PlayCommand::GetInstance();

		if (command->GetUpUI()) {
			selectIndex_--;
		} else if (command->GetDownUI()) {
			selectIndex_++;
		}

		selectIndex_ = std::clamp(selectIndex_, 0, kCameraMenuCount - 1);

		scrollIndex_ = std::lerp(scrollIndex_, static_cast<float>(selectIndex_), scrollSpeed_);

		for (int i = 0; i < static_cast<int>(cameraMenuTexts_.size()); ++i) {
			float offset = static_cast<float>(i) - scrollIndex_;

			cameraMenuTexts_[i].SetPosition({cameraBasePos_.x + offset * menuOffset_.x, cameraBasePos_.y + offset * menuOffset_.y});

			cameraMenuTexts_[i].UpdateLayout(false);
			cameraMenuTexts_[i].Update(false);
		}

		if (command->GetESCAPE() || (selectIndex_ == 4 && command->GetDESIDE())) {
			state_ = State::kMain;
			selectIndex_ = 0;
		}
		UpdateCameraSettings();
		UpdateCameraUI();
		break;
	}
	case Option::State::kSound:
		break;
	case Option::State::kView:
		break;
	default:
		break;
	}

	window_->Update();
}
void Option::Draw() {
	auto* spriteCommon = SpriteCommon::GetInstance();

	spriteCommon->DrawCommon();
	window_->Draw();

	if (state_ == State::kCamera) {
		selectFrame_->Draw();

		if (std::abs(2.0f - scrollIndex_) <= 2.0f) {
			verticalButton_->Draw();
		}

		if (std::abs(3.0f - scrollIndex_) <= 2.0f) {
			horizontalButton_->Draw();
		}
	}

	spriteCommon->DrawCommonFont();

	switch (state_) {
	case State::kMain:
		for (auto& text : menuTexts_) {
			text.Draw();
		}
		break;

	case State::kCamera:
		for (int i = 0; i < static_cast<int>(cameraMenuTexts_.size()); ++i) {

			if (std::abs(i - scrollIndex_) > 2.0f) {
				continue;
			}

			cameraMenuTexts_[i].Draw();
		}

		if (std::abs(scrollIndex_) <= 2.0f) {
			verticalValue_.Draw();
		}

		if (std::abs(1.0f - scrollIndex_) <= 2.0f) {
			horizontalValue_.Draw();
		}
		break;

	default:
		break;
	}
}