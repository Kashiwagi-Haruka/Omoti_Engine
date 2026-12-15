#include "SpecialText.h"
#include "Object/Load/GameLoad.h"

void SpecialText::Initialize(std::string string){ 
	changeStart_ = false; 
	//std::unique_ptr<Sprite> StartSprite;
	//StartSprite->Initialize(GameLoad::GetInstance()->GetTextureHandle("specialText"));
	//stringSprites_.push_back(StartSprite);
	//for (auto& stringSprite : stringSprites_) {
	//	
	/*}*/
}
Vector2 SpecialText::GetAlphabetPosition(std::string alphabet) {
	Vector2 position = {0.0f,0.0f};
	if ("a") {
		position.x = stringUVSize_.x * 2;
	} else if ("b") {
		position.x = stringUVSize_.x * 3;
	} else if ("c") {
		position.x = stringUVSize_.x * 4;
	} else if ("d") {
		position.x = stringUVSize_.x * 5;
	} else if ("e") {
		position.x = stringUVSize_.x * 6;
	} else if ("f") {
		position.x = stringUVSize_.x * 7;
	} else if ("g") {
		position.x = stringUVSize_.x * 8;
	} else if ("i") {
		position.x = stringUVSize_.x * 9;
	} else if ("j") {
		position.x = stringUVSize_.x * 10;
	} else if ("k") {
		position.x = stringUVSize_.x * 11;
	} else if ("l") {
		position.x = stringUVSize_.x * 12;
	} else if ("m") {
		position.x = stringUVSize_.x * 13;
	} else if ("n") {
		position.x = stringUVSize_.x * 14;
	} else if ("o") {
		position.x = stringUVSize_.x * 15;
	} else if ("p") {
		position.x = stringUVSize_.x * 16;
	} else if ("q") {
		position.x = stringUVSize_.x * 17;
	} else if ("r") {
		position.x = stringUVSize_.x * 18;
	} else if ("s") {
		position.x = stringUVSize_.x * 19;
	} else if ("t") {
		position.x = stringUVSize_.x * 20;
	} else if ("u") {
		position.x = stringUVSize_.x * 21;
	} else if ("v") {
		position.x = stringUVSize_.x * 22;
	} else if ("w") {
		position.x = stringUVSize_.x * 23;
	} else if ("x") {
		position.x = stringUVSize_.x * 24;
	} else if ("y") {
		position.x = stringUVSize_.x * 25;
	} else if ("z") {
		position.x = stringUVSize_.x * 26;
	}

	return position;
}
void SpecialText::ChangeStart() { changeStart_ = true; }
void SpecialText::Update() {

}
void SpecialText::Draw() {}