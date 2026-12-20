#pragma once
#include <array>
#include <memory>
#include "Primitive/Primitive.h"
#include "Text/Text.h"
#include "Inventory/EquipmentDatabase.h"

#include <cstdint>
#include <string>
#include <vector>

class Team;
class Camera;
enum class EquipmentMenuState {

	Slot,

	List,

	Upgrade,

	ConfirmEquip,

	ConfirmDelete,

	Items
};

class CharacterDisplayEquip {

	std::array<std::unique_ptr<Primitive>, 5> viewEquipment_;
	std::array<Transform, 5> viewEquipmentTransform_;
	float distance_ = 2.0f; //中心からの距離
	Vector3 centerTranslate_;
	Camera* camera_;

	EquipmentMenuState state_ = EquipmentMenuState::Slot;

	EquipmentTypes selectedType_ = EquipmentTypes::HEAD;

	std::string characterName_;

	std::string exchangeOwner_;

	std::uint64_t selectedID_ = 0;

	std::vector<std::uint64_t> equipmentIDs_;

	int selectedIndex_ = 0;

	int sortType_ = 0;

	bool consumedBack_ = false;

	bool textInitialized_ = false;

	bool hasDisplayData_ = false;

	std::u32string message_;

	std::array<Text, 5> slotTexts_;

	std::array<Text, 10> listTexts_;

	std::array<Text, 14> detailTexts_;

	Text guideText_;

	Text messageText_;

	void InitializeTexts();

	void RefreshList();

	void RefreshTexts();

	void UpdateSlotInput(Team& team);

	void UpdateListInput(Team& team);

	void UpdateUpgradeInput(Team& team);

	void UpdateConfirmInput(Team& team);

	void ApplyChange(Team& team);

	void SetText(Text& text, const std::u32string& value);

public:
	void Initialize();
	void Update();
	void Draw();
	void SetCamera(Camera* camera);
	void SetTranslate(Vector3 centerTranslate) { centerTranslate_ = {centerTranslate.x,centerTranslate.y+0.5f,centerTranslate.z}; };
	void UpdateEquipmentUI(Team& team, const std::string& characterName);

	void DrawEquipmentUI();

	bool IsSubMenuOpen() const { return state_ != EquipmentMenuState::Slot; }

	bool ConsumedBack() const { return consumedBack_; }

	void ResetMenu() {

		state_ = EquipmentMenuState::Slot;

		selectedIndex_ = 0;

		selectedID_ = 0;

		consumedBack_ = false;

		exchangeOwner_.clear();

		message_.clear();
	}
};
