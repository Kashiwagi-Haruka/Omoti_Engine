#pragma once

#include "GameSettings.h"
#include "Sprite.h"
#include "Text/Text.h"

#include <array>
#include <memory>
#include <span>
#include <string>
#include <vector>

class Option {
public:
	enum class State { kMain, kCamera, kSound, kView };

	enum class Menu { kCAMERA, kSOUND, kVIEW, kBACK };

	enum class Direction { Up, Down, Left, Right };

public:
	Option();
	~Option();

	void Initialize();
	void Open();
	void Update();
	void Draw();

	bool GetIsEnd() const { return isEnd_; }

private:
	// メニュー管理
	State state_ = State::kMain;
	Menu menu_ = Menu::kCAMERA;

	int selectIndex_ = 0;
	bool isEnd_ = false;

	// スクロール
	float scrollIndex_ = 0.0f;
	float scrollSpeed_ = 0.15f;

	Vector2 cameraBasePos_ = {500.0f, 350.0f};
	Vector2 menuOffset_ = {32.0f, 70.0f};
	Vector2 valueBasePos_ = {850.0f, 350.0f};

	// テキスト
	std::vector<Text> menuTexts_;
	std::vector<Text> cameraMenuTexts_;
	std::vector<Text> soundMenuTexts_;
	std::vector<Text> viewMenuTexts_;

	std::array<Text, 4> valueTexts_;

	// ウィンドウ
	std::unique_ptr<Sprite> window_;
	std::unique_ptr<Sprite> selectFrame_;

	// ON/OFFボタン
	std::array<std::unique_ptr<Sprite>, 3> toggleButtons_;

	Vector2 buttonSize_ = {210.0f, 70.0f};

	// 方向ボタン
	static constexpr int kDirectionCount = 4;

	std::array<std::unique_ptr<Sprite>, kDirectionCount> directionButtons_;

	std::array<float, kDirectionCount> directionTimers_{};

	std::array<Vector2, kDirectionCount> directionBasePos_ = {
	    Vector2{430.0f, 140.0f},
        Vector2{560.0f, 560.0f},
        Vector2{710.0f, 350.0f},
        Vector2{990.0f, 350.0f}
    };

private:
	// 初期化
	void CreateMenuTexts(uint32_t fontHandle, std::span<const std::u32string> strings, std::vector<Text>& texts);

	void InitializeDirectionButtons();

	// 更新
	void UpdateMain();
	void UpdateScroll(std::vector<Text>& texts);
	void UpdateTextPositions(std::vector<Text>& texts);
	void UpdateSettingInput();
	void UpdateSettingValues();

	// 設定変更
	void UpdateCameraSettings(int direction);
	void UpdateSoundSettings(int direction);
	void UpdateViewSettings(int direction);

	void ApplySoundSettings();

	// 方向ボタン
	void PlayDirectionAnimation(Direction direction);
	void UpdateDirectionButtons(float deltaTime);

	// 描画
	void DrawDirectionButtons();
	void DrawSettingValues();

	// 共通処理
	int GetMenuCount() const;
	bool IsVisible(int index) const;
};