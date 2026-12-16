#pragma once
#include <string>
#include <vector>
#include <memory>
#include "Sprite.h"
class SpecialText {

	std::string string_;
	bool changeStart_;
	std::vector<std::unique_ptr<Sprite>> stringSprites_;

	const Vector2 stringUVSize_{50.0f, 50.0f};

	Vector2 size_;
	Vector2 rotate_;
	Vector2 position_;
	Vector2 Anchor_;

	
	Vector2 GetAlphabetPosition(char alphabet);
	void AddSprite(Vector2 position);

public:

	//通常文字にタイプ変化するかしないか
	void Initialize(std::string string);
	void ChangeStart();
	void Update();
	void Draw();


};
