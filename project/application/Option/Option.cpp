#define NOMINMAX
#include "Option.h"

#include "DirectXCommon.h"
#include "Input.h"
#include "Object/Load/GameLoad.h"
#include "PlayCommand/PlayCommand.h"
#include "SpriteCommon.h"
#include "Text/FreetypeManager/FreeTypeManager.h"
#include "TextureManager.h"

#include "AudioManager/BGMManager/BGMManager.h"
#include "AudioManager/SEManager/SEManager.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <string>

namespace {

constexpr int kMenuCount = 4;
constexpr int kCameraMenuCount = 5;
constexpr int kSoundMenuCount = 4;
constexpr int kViewMenuCount = 5;

constexpr std::array<Option::Menu, kMenuCount> menuActions = {Option::Menu::kCAMERA, Option::Menu::kSOUND, Option::Menu::kVIEW, Option::Menu::kBACK};

const std::u32string menuStrings[kMenuCount] = {U"カメラ", U"サウンド", U"表示", U"戻る"};

const std::u32string cameraMenuStrings[kCameraMenuCount] = {U"縦感度", U"横感度", U"上下反転", U"左右反転", U"戻る"};

const std::u32string soundMenuStrings[kSoundMenuCount] = {U"マスター音量", U"BGM音量", U"SE音量", U"戻る"};

const std::u32string viewMenuStrings[kViewMenuCount] = {U"メニューUI", U"アタックUI", U"リモートカメラ", U"カメラ角度", U"戻る"};

constexpr float kDirectionDuration = 0.16f;
constexpr float kDirectionDistance = 12.0f;

} // namespace

//--------------------------------------------------
// コンストラクタ
//--------------------------------------------------

Option::Option() {

	window_ = std::make_unique<Sprite>();
	selectFrame_ = std::make_unique<Sprite>();
}

Option::~Option() = default;

//--------------------------------------------------
// 初期化
//--------------------------------------------------

void Option::Initialize() {

	uint32_t fontHandle = FreeTypeManager::CreateFace("Resources/Font/JF-Dot-jiskan24-2000.ttf", 0);

	FreeTypeManager::SetPixelSizes(fontHandle, 42, 42);

	CreateMenuTexts(fontHandle, menuStrings, menuTexts_);

	CreateMenuTexts(fontHandle, cameraMenuStrings, cameraMenuTexts_);

	CreateMenuTexts(fontHandle, soundMenuStrings, soundMenuTexts_);

	CreateMenuTexts(fontHandle, viewMenuStrings, viewMenuTexts_);

	// 数値表示
	for (auto& text : valueTexts_) {

		text.Initialize(fontHandle);
		text.SetSize({220.0f, 100.0f});
		text.SetAlign(TextAlign::Center);
		text.SetColor({1.0f, 1.0f, 1.0f, 1.0f});
	}

	auto* load = GameLoad::GetInstance();

	// ウィンドウ
	window_->Initialize(load->GetTextureHandle("optionWindow"));

	window_->SetScale({1280.0f, 720.0f});
	window_->SetPosition({0.0f, 0.0f});
	window_->Update();

	// 固定選択枠
	selectFrame_->Initialize(load->GetTextureHandle("optionFrame"));

	selectFrame_->SetScale({1280.0f, 720.0f});
	selectFrame_->SetPosition({0.0f, 0.0f});
	selectFrame_->Update();

	// ON/OFF
	uint32_t buttonHandle = load->GetTextureHandle("optionONOFF");

	for (auto& button : toggleButtons_) {

		button = std::make_unique<Sprite>();
		button->Initialize(buttonHandle);
		button->SetAnchorPoint({0.5f, 0.5f});
		button->SetScale(buttonSize_);
	}

	InitializeDirectionButtons();

	Open();
}

//--------------------------------------------------
// 文字生成
//--------------------------------------------------

void Option::CreateMenuTexts(uint32_t fontHandle, std::span<const std::u32string> strings, std::vector<Text>& texts) {

	texts.clear();
	texts.reserve(strings.size());

	for (size_t i = 0; i < strings.size(); ++i) {

		texts.emplace_back();

		Text& text = texts.back();

		float index = static_cast<float>(i);

		text.Initialize(fontHandle);
		text.SetSize({420.0f, 100.0f});
		text.SetString(strings[i]);

		text.SetPosition({400.0f + index * menuOffset_.x, 270.0f + index * menuOffset_.y});

		text.SetAlign(TextAlign::Center);
		text.SetColor({1.0f, 1.0f, 1.0f, 1.0f});
		text.UpdateLayout(false);
	}
}

//--------------------------------------------------
// 方向ボタン初期化
//--------------------------------------------------

void Option::InitializeDirectionButtons() {

	constexpr float pi = std::numbers::pi_v<float>;

	const std::array<float, 4> rotations = {0.0f, pi, -pi * 0.5f, pi * 0.5f};

	uint32_t handle = GameLoad::GetInstance()->GetTextureHandle("optionDirection");

	for (int i = 0; i < kDirectionCount; ++i) {

		auto& button = directionButtons_[i];

		button = std::make_unique<Sprite>();
		button->Initialize(handle);
		button->SetAnchorPoint({0.5f, 0.5f});
		button->SetScale({200.0f, 200.0f});
		button->SetRotation(rotations[i]);
		button->SetPosition(directionBasePos_[i]);
		button->Update();
	}
}

//--------------------------------------------------
// オプションを開く
//--------------------------------------------------

void Option::Open() {

	state_ = State::kMain;
	menu_ = Menu::kCAMERA;

	selectIndex_ = 0;
	scrollIndex_ = 0.0f;
	isEnd_ = false;

	directionTimers_.fill(0.0f);

	for (int i = 0; i < static_cast<int>(menuTexts_.size()); ++i) {

		menuTexts_[i].SetColor(i == selectIndex_ ? Vector4{1.0f, 1.0f, 1.0f, 1.0f} : Vector4{0.6f, 0.8f, 0.85f, 1.0f});

		menuTexts_[i].Update(false);
	}
}

//--------------------------------------------------
// 更新
//--------------------------------------------------

void Option::Update() {

	const State previousState = state_;

	switch (state_) {

	case State::kMain:
		UpdateMain();
		break;

	case State::kCamera:
		UpdateScroll(cameraMenuTexts_);
		break;

	case State::kSound:
		UpdateScroll(soundMenuTexts_);
		break;

	case State::kView:
		UpdateScroll(viewMenuTexts_);
		break;
	}

	if (state_ != State::kMain) {

		// 画面切り替え直後の座標更新
		if (previousState != state_) {

			switch (state_) {

			case State::kCamera:
				UpdateTextPositions(cameraMenuTexts_);
				break;

			case State::kSound:
				UpdateTextPositions(soundMenuTexts_);
				break;

			case State::kView:
				UpdateTextPositions(viewMenuTexts_);
				break;

			default:
				break;
			}
		}

		// 遷移したフレームでは設定入力を受け付けない
		if (previousState == state_) {
			UpdateSettingInput();
		}

		UpdateSettingValues();

		selectFrame_->Update();
	}

	float deltaTime = SpriteCommon::GetInstance()->GetDxCommon()->GetDeltaTime();

	UpdateDirectionButtons(deltaTime);

	window_->Update();
}

//--------------------------------------------------
// メインメニュー更新
//--------------------------------------------------

void Option::UpdateMain() {

	auto* command = PlayCommand::GetInstance();

	if (command->GetUpUI() && !command->GetDownUI()) {

		selectIndex_ = (selectIndex_ + kMenuCount - 1) % kMenuCount;

	} else if (command->GetDownUI() && !command->GetUpUI()) {

		selectIndex_ = (selectIndex_ + 1) % kMenuCount;
	}

	for (int i = 0; i < kMenuCount; ++i) {

		menuTexts_[i].SetColor(i == selectIndex_ ? Vector4{1.0f, 1.0f, 1.0f, 1.0f} : Vector4{0.6f, 0.8f, 0.85f, 1.0f});

		menuTexts_[i].Update(false);
	}

	if (command->GetESCAPE()) {

		isEnd_ = true;
		return;
	}

	if (!command->GetDESIDE()) {
		return;
	}

	menu_ = menuActions[selectIndex_];

	switch (menu_) {

	case Menu::kCAMERA:
		state_ = State::kCamera;
		break;

	case Menu::kSOUND:
		state_ = State::kSound;
		break;

	case Menu::kVIEW:
		state_ = State::kView;
		break;

	case Menu::kBACK:
		isEnd_ = true;
		return;
	}

	selectIndex_ = 0;
	scrollIndex_ = 0.0f;

	directionTimers_.fill(0.0f);
}

//--------------------------------------------------
// スクロール更新
//--------------------------------------------------

void Option::UpdateScroll(std::vector<Text>& texts) {

	if (texts.empty()) {
		return;
	}

	auto* command = PlayCommand::GetInstance();

	int count = static_cast<int>(texts.size());

	if (command->GetUpUI() && !command->GetDownUI() && selectIndex_ > 0) {

		--selectIndex_;
		PlayDirectionAnimation(Direction::Up);

	} else if (command->GetDownUI() && !command->GetUpUI() && selectIndex_ < count - 1) {

		++selectIndex_;
		PlayDirectionAnimation(Direction::Down);
	}

	float deltaTime = SpriteCommon::GetInstance()->GetDxCommon()->GetDeltaTime();

	// FPSに依存しにくい補間
	float t = 1.0f - std::pow(1.0f - scrollSpeed_, 60.0f * std::max(deltaTime, 0.0f));

	scrollIndex_ = std::lerp(scrollIndex_, static_cast<float>(selectIndex_), t);

	if (std::abs(scrollIndex_ - selectIndex_) < 0.001f) {
		scrollIndex_ = static_cast<float>(selectIndex_);
	}

	UpdateTextPositions(texts);

	bool isBack = selectIndex_ == count - 1 && std::abs(scrollIndex_ - selectIndex_) < 0.1f && command->GetDESIDE();

	if (command->GetESCAPE() || isBack) {

		state_ = State::kMain;
		selectIndex_ = static_cast<int>(menu_);
		scrollIndex_ = 0.0f;

		directionTimers_.fill(0.0f);
	}
}

//--------------------------------------------------
// 文字位置更新
//--------------------------------------------------

void Option::UpdateTextPositions(std::vector<Text>& texts) {

	for (int i = 0; i < static_cast<int>(texts.size()); ++i) {

		float offset = static_cast<float>(i) - scrollIndex_;

		texts[i].SetPosition({cameraBasePos_.x + offset * menuOffset_.x, cameraBasePos_.y + offset * menuOffset_.y});

		texts[i].SetColor({1.0f, 1.0f, 1.0f, 1.0f});

		texts[i].UpdateLayout(false);
		texts[i].Update(false);
	}
}

//--------------------------------------------------
// 左右入力
//--------------------------------------------------

void Option::UpdateSettingInput() {

	if (selectIndex_ == GetMenuCount() - 1) {
		return;
	}

	if (std::abs(scrollIndex_ - selectIndex_) > 0.1f) {
		return;
	}

	auto* input = Input::GetInstance();

	bool left = input->TriggerKey(DIK_LEFT) || input->TriggerKey(DIK_A) || input->TriggerButton(Input::PadButton::kButtonLeft);

	bool right = input->TriggerKey(DIK_RIGHT) || input->TriggerKey(DIK_D) || input->TriggerButton(Input::PadButton::kButtonRight);

	if (left == right) {
		return;
	}

	int direction = right ? 1 : -1;

	PlayDirectionAnimation(right ? Direction::Right : Direction::Left);

	switch (state_) {

	case State::kCamera:
		UpdateCameraSettings(direction);
		break;

	case State::kSound:
		UpdateSoundSettings(direction);
		break;

	case State::kView:
		UpdateViewSettings(direction);
		break;

	default:
		break;
	}
}

//--------------------------------------------------
// カメラ設定
//--------------------------------------------------

void Option::UpdateCameraSettings(int direction) {

	int amount = direction * 5;

	switch (selectIndex_) {

	case 0:
		GameSettings::verticalSensitivity = std::clamp(GameSettings::verticalSensitivity + amount, 5, 100);
		break;

	case 1:
		GameSettings::horizontalSensitivity = std::clamp(GameSettings::horizontalSensitivity + amount, 5, 100);
		break;

	case 2:
		GameSettings::invertVertical = !GameSettings::invertVertical;
		break;

	case 3:
		GameSettings::invertHorizontal = !GameSettings::invertHorizontal;
		break;

	default:
		break;
	}
}

//--------------------------------------------------
// サウンド設定
//--------------------------------------------------

void Option::UpdateSoundSettings(int direction) {

	int amount = direction * 5;

	switch (selectIndex_) {

	case 0:
		GameSettings::masterVolume = std::clamp(GameSettings::masterVolume + amount, 0, 100);
		break;

	case 1:
		GameSettings::bgmVolume = std::clamp(GameSettings::bgmVolume + amount, 0, 100);
		break;

	case 2:
		GameSettings::seVolume = std::clamp(GameSettings::seVolume + amount, 0, 100);
		break;

	default:
		return;
	}

	ApplySoundSettings();
}

//--------------------------------------------------
// 音量反映
//--------------------------------------------------

void Option::ApplySoundSettings() {

	float master = GameSettings::masterVolume / 100.0f;

	float bgm = GameSettings::bgmVolume / 100.0f;
	float se = GameSettings::seVolume / 100.0f;

	BGMManager::GetInstance()->SetMasterVolume(master * bgm);

	SEManager::GetInstance()->SetMasterVolume(master * se);
}

//--------------------------------------------------
// 表示設定
//--------------------------------------------------

void Option::UpdateViewSettings(int direction) {

	switch (selectIndex_) {

	case 0:
		GameSettings::showMenuUI = !GameSettings::showMenuUI;
		break;

	case 1:
		GameSettings::showAttackUI = !GameSettings::showAttackUI;
		break;

	case 2:
		GameSettings::showRemoteCamera = !GameSettings::showRemoteCamera;
		break;

	case 3:
		GameSettings::remoteCameraAngle = direction < 0 ? GameSettings::RemoteCameraAngle::Default : GameSettings::RemoteCameraAngle::TopDown;
		break;

	default:
		break;
	}
}

//--------------------------------------------------
// 設定値の表示更新
//--------------------------------------------------

void Option::UpdateSettingValues() {

	auto updateText = [&](int index, const std::u32string& value) {
		float offset = index - scrollIndex_;

		auto& text = valueTexts_[index];

		text.SetString(value);

		text.SetPosition({valueBasePos_.x, valueBasePos_.y + offset * menuOffset_.y});

		text.UpdateLayout(false);
		text.Update(false);
	};

	auto updateNumber = [&](int index, int value) {
		std::string str = std::to_string(value);

		updateText(index, std::u32string(str.begin(), str.end()));
	};

	uint32_t handle = GameLoad::GetInstance()->GetTextureHandle("optionONOFF");

	const auto& meta = TextureManager::GetInstance()->GetMetaData(handle);

	float width = static_cast<float>(meta.width) * 0.5f;
	float height = static_cast<float>(meta.height);

	auto updateButton = [&](int buttonIndex, int menuIndex, bool enabled) {
		auto& button = toggleButtons_[buttonIndex];

		float offset = menuIndex - scrollIndex_;

		button->SetPosition({valueBasePos_.x, valueBasePos_.y + offset * menuOffset_.y});

		if (width > 0.0f && height > 0.0f) {

			button->SetTextureRange({enabled ? 0.0f : width, 0.0f}, {width, height});
		}

		button->Update();
	};

	switch (state_) {

	case State::kCamera:

		updateNumber(0, GameSettings::verticalSensitivity);

		updateNumber(1, GameSettings::horizontalSensitivity);

		updateButton(0, 2, GameSettings::invertVertical);

		updateButton(1, 3, GameSettings::invertHorizontal);

		break;

	case State::kSound:

		updateNumber(0, GameSettings::masterVolume);
		updateNumber(1, GameSettings::bgmVolume);
		updateNumber(2, GameSettings::seVolume);

		break;

	case State::kView:

		updateButton(0, 0, GameSettings::showMenuUI);

		updateButton(1, 1, GameSettings::showAttackUI);

		updateButton(2, 2, GameSettings::showRemoteCamera);

		updateText(3, GameSettings::remoteCameraAngle == GameSettings::RemoteCameraAngle::Default ? U"通常" : U"真上");

		break;

	default:
		break;
	}
}

//--------------------------------------------------
// 方向ボタンのアニメーション開始
//--------------------------------------------------

void Option::PlayDirectionAnimation(Direction direction) { directionTimers_[static_cast<int>(direction)] = kDirectionDuration; }

//--------------------------------------------------
// 方向ボタン更新
//--------------------------------------------------

void Option::UpdateDirectionButtons(float deltaTime) {

	const std::array<Vector2, 4> directions = {
	    Vector2{0.0f,  -1.0f},
        Vector2{0.0f,  1.0f },
        Vector2{-1.0f, 0.0f },
        Vector2{1.0f,  0.0f }
    };

	for (int i = 0; i < kDirectionCount; ++i) {

		directionTimers_[i] = std::max(0.0f, directionTimers_[i] - deltaTime);

		float t = directionTimers_[i] / kDirectionDuration;

		float offset = std::sin(t * std::numbers::pi_v<float>) * kDirectionDistance;

		Vector2 position = {
		    directionBasePos_[i].x + directions[i].x * offset,

		    directionBasePos_[i].y + directions[i].y * offset};

		directionButtons_[i]->SetPosition(position);
		directionButtons_[i]->Update();
	}
}

//--------------------------------------------------
// 項目数
//--------------------------------------------------

int Option::GetMenuCount() const {

	switch (state_) {

	case State::kMain:
		return kMenuCount;

	case State::kCamera:
		return kCameraMenuCount;

	case State::kSound:
		return kSoundMenuCount;

	case State::kView:
		return kViewMenuCount;

	default:
		return 0;
	}
}

//--------------------------------------------------
// 表示範囲
//--------------------------------------------------

bool Option::IsVisible(int index) const { return std::abs(static_cast<float>(index) - scrollIndex_) <= 2.0f; }

//--------------------------------------------------
// 方向ボタン描画
//--------------------------------------------------

void Option::DrawDirectionButtons() {

	int count = GetMenuCount();

	if (state_ == State::kMain || count == 0) {
		return;
	}

	if (selectIndex_ > 0 || directionTimers_[0] > 0.0f) {
		directionButtons_[0]->Draw();
	}

	if (selectIndex_ < count - 1 || directionTimers_[1] > 0.0f) {

		directionButtons_[1]->Draw();
	}

	if (selectIndex_ != count - 1 && std::abs(scrollIndex_ - selectIndex_) < 0.1f) {

		directionButtons_[2]->Draw();
		directionButtons_[3]->Draw();
	}
}

//--------------------------------------------------
// 設定値描画
//--------------------------------------------------

void Option::DrawSettingValues() {

	auto* common = SpriteCommon::GetInstance();

	common->DrawCommon();

	if (state_ == State::kCamera) {

		if (IsVisible(2)) {
			toggleButtons_[0]->Draw();
		}

		if (IsVisible(3)) {
			toggleButtons_[1]->Draw();
		}
	}

	if (state_ == State::kView) {

		for (int i = 0; i < 3; ++i) {

			if (IsVisible(i)) {
				toggleButtons_[i]->Draw();
			}
		}
	}

	common->DrawCommonFont();

	switch (state_) {

	case State::kCamera:

		for (int i = 0; i < 2; ++i) {

			if (IsVisible(i)) {
				valueTexts_[i].Draw();
			}
		}

		break;

	case State::kSound:

		for (int i = 0; i < 3; ++i) {

			if (IsVisible(i)) {
				valueTexts_[i].Draw();
			}
		}

		break;

	case State::kView:

		if (IsVisible(3)) {
			valueTexts_[3].Draw();
		}

		break;

	default:
		break;
	}
}

//--------------------------------------------------
// 描画
//--------------------------------------------------

void Option::Draw() {

	auto* common = SpriteCommon::GetInstance();

	common->DrawCommon();

	window_->Draw();

	if (state_ != State::kMain) {

		selectFrame_->Draw();

		DrawDirectionButtons();
		DrawSettingValues();
	}

	common->DrawCommonFont();

	auto drawTexts = [&](std::vector<Text>& texts) {
		for (int i = 0; i < static_cast<int>(texts.size()); ++i) {

			if (IsVisible(i)) {
				texts[i].Draw();
			}
		}
	};

	switch (state_) {

	case State::kMain:

		for (auto& text : menuTexts_) {
			text.Draw();
		}

		break;

	case State::kCamera:
		drawTexts(cameraMenuTexts_);
		break;

	case State::kSound:
		drawTexts(soundMenuTexts_);
		break;

	case State::kView:
		drawTexts(viewMenuTexts_);
		break;
	}
}