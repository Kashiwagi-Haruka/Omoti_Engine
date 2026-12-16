#include <array>
enum class EquipmentTypes{
	HEAD,//頭
	NECK,//首
	CHEST,//胸
	PANTS,//ズボン
	SHOES,//靴
};

enum class EquipUpParametersType{ 
	//HP実数値
	HPRealValue,
	//HPパーセント
	HPPercent,
	//攻撃実数値
	AttackRealValue,
	//攻撃パーセント
	AttackPercent,
	//防御実数値
	DiffenceRealValue,
	//防御パーセント
	DiffencePercent,
	// クリティカル率
	CriticalRate,
	// クリティカルダメージ
	CriticalDamage,
	// 属性親和度
	AttributeAffinity,

};

enum class EquipmentName {
	// 旅立ちの日
	TheDayofDeparture,
	// 科学者
	Scientist

};

struct EquipParameters{
	EquipUpParametersType parameter;
	
	int upGreatCount = 0;
};

class BaseEquipment{
	EquipmentTypes type_;
	EquipmentName name_;
	std::array<EquipParameters,4> parameter_;
	std::array<std::array<float, 5>, 4> upGreatValue_;
};