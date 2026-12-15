#pragma once
#include "Sprite.h"
#include <memory>
class Menu {
public:
    Menu();
    ~Menu();
    void Initialize();
    void Update();
    void Draw();

private:
    std::unique_ptr<Sprite> pauseSprite_;
	std::unique_ptr<Sprite> characterDisplaySprite_;
	std::unique_ptr<Sprite> teamSelectSprite_;
	std::unique_ptr<Sprite> helpSprite_;

    std::unique_ptr<Sprite> pauseKeyboardSprite_;
	std::unique_ptr<Sprite> characterDisplayKeyboardSprite_;
	std::unique_ptr<Sprite> teamSelectKeyboardSprite_;
    std::unique_ptr<Sprite> helpKeyboardSprite_;
	// Pad操作中か
	bool isUsingPad_ = false;

	// キーボード用テクスチャ
	uint32_t pauseKeyTexture_ = 0;
	uint32_t helpKeyTexture_ = 0;

	// Pad用テクスチャ
	uint32_t pausePadTexture_ = 0;
	uint32_t helpPadTexture_ = 0;

	// 入力デバイスの更新
	void UpdateInputDevice();

	// 操作UIの切り替え
	void ChangeInputUI();
    void UpdateIcon(Sprite* sprite,Sprite* keyboardSprite);
};