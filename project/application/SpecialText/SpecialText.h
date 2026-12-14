#pragma once
#include <string>
class SpecialText {

	std::string string_;

public:
	//通常文字にタイプ変化するかしないか
	void Initialize(std::string string,bool isChange);
	void Update();
	void Draw();


};
