#pragma once
#include "Text/Text.h"
#include "Sprite.h"
#include <vector>
#include <memory>
class Option {
public:
	enum class State { kMain, kCamera, kSound, kView };
	enum class Menu {
		// カメラ
		kCAMERA,
		// 音
		kSOUND,
		// 表示
		kVIEW,
		// 戻る
		kBACK,
	};


	Menu menu_;
	int selectIndex_;
	State state_;
	bool isEnd_;
	Vector2 cameraBasePos_ = {500.0f, 350.0f};
	float scrollIndex_ = 0.0f;
	float scrollSpeed_ = 0.15f;
	
	std::vector<Text> menuTexts_;	
	std::vector<Text> cameraMenuTexts_;
	std::unique_ptr<Sprite> window_;
	std::unique_ptr<Sprite> selectFrame_;

	Vector2 menuOffset_ = {32.0f,70.0f};
	

public:

	Option();
	~Option();
	void Initialize();
	void Open();
	void Update();
	void Draw();
	bool GetIsEnd() const { return isEnd_; };
};
