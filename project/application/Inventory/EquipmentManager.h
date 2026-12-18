#pragma once
#include "Object/Characters/Playable/Base/Equipment.h"
class EquipmentManager {

	public:

	// 装備する
	void Equip();
	//	装備を外す
	void UnEquip();
	//装備中のID取得
	int GetEquippedID()const;
	// 全5部位の取得
	EquipmentTypes GetEquipmentItems() const;
	//	装備中か確認
	bool isEquipped()const;
	//誰が装備しているか取得
	void GetEquipmentOwner();


};
