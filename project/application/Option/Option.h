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

	
	std::vector<Text> menuTexts_;	
	std::unique_ptr<Sprite> window_;

public:

	Option();
	~Option();
	void Initialize();
	void Open();
	void Update();
	void Draw();
	bool GetIsEnd() const { return isEnd_; };
};
