#include "CharacterDisplayEquip.h"
#include "Camera.h"
#include "Function.h"
#include "Object3d/Object3dCommon.h"
#include <cmath>
#include <numbers>

#include "GameData/GameData.h"
#include "Team/Team.h"

#include "Input.h"
#include "PlayCommand/PlayCommand.h"
#include "SpriteCommon.h"

#include "Text/FreeTypeManager/FreeTypeManager.h"

#include <algorithm>

namespace {

using DB = EquipmentDatabase;

constexpr int kVisibleCount = 10;

} // namespace

void CharacterDisplayEquip::SetCamera(Camera* camera){ camera_ = camera; }

void CharacterDisplayEquip::Initialize() { 

	for (int i = 0; i < 5; i++) {
		viewEquipment_[i] = std::make_unique<Primitive>();
		viewEquipment_[i]->Initialize(Primitive::PrimitiveName::Circle);
		viewEquipment_[i]->SetEnableLighting(false);
		viewEquipmentTransform_[i].scale = {10.0f, 10.0f, 10.0f};
		viewEquipmentTransform_[i].rotate = {std::numbers::pi_v<float>/2.0f, 0.0f, 0.0f};
		viewEquipmentTransform_[i].translate = {std::cosf(std::numbers::pi_v<float> * (1.0f*i / 5.0f)) * distance_, 0.0f, std::sinf(std::numbers::pi_v<float> * (1.0f*i / 5.0f)) * distance_};
	}



}
void CharacterDisplayEquip::Update() {
	for (int i = 0; i < 5; i++) {
		viewEquipment_[i]->SetCamera(camera_);
		viewEquipment_[i]->SetTranslate(viewEquipmentTransform_[i].translate+centerTranslate_);
		viewEquipment_[i]->Update();
	}

}
void CharacterDisplayEquip::Draw() {
	Object3dCommon::GetInstance()->DrawCommon(Object3dCommon::DrawCommonType::NoCull);
	for (int i = 0; i < 5; i++) {
		viewEquipment_[i]->Draw();
	}
}
void CharacterDisplayEquip::InitializeTexts() {

	if (textInitialized_) {
		return;
	}

	const auto font = FreeTypeManager::CreateFace("Resources/Font/irohakakuC-Bold.ttf", 0);

	FreeTypeManager::SetPixelSizes(font, 22, 22);

	auto initialize = [font](Text& text, float x, float y, float width) {
		text.Initialize(font);

		text.SetSize({width, 32.0f});

		text.SetPosition({x, y});

		text.SetAlign(TextAlign::Left);

		text.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

		text.SetString(U"");

		text.UpdateLayout(false);
	};

	for (int i = 0; i < 5; ++i) {

		initialize(slotTexts_[i], 280.0f, 200.0f + i * 55.0f, 450.0f);
	}

	for (int i = 0; i < 10; ++i) {

		initialize(listTexts_[i], 260.0f, 145.0f + i * 40.0f, 510.0f);
	}

	for (int i = 0; i < 14; ++i) {

		initialize(detailTexts_[i], 815.0f, 110.0f + i * 34.0f, 455.0f);
	}

	initialize(guideText_, 220.0f, 650.0f, 1050.0f);

	initialize(messageText_, 260.0f, 600.0f, 1000.0f);

	textInitialized_ = true;
}

void CharacterDisplayEquip::SetText(Text& text, const std::u32string& value) {

	text.SetString(value);

	text.UpdateLayout(false);

	text.Update(false);
}
void CharacterDisplayEquip::RefreshList() {

	const auto& bag = GameData::GetInstance().GetBag();

	equipmentIDs_ = bag.GetEquipmentList(selectedType_);

	std::sort(
	    equipmentIDs_.begin(), equipmentIDs_.end(),

	    [&](std::uint64_t a, std::uint64_t b) {
		    const auto* left = bag.GetEquipment(a);

		    const auto* right = bag.GetEquipment(b);

		    if (!left || !right) {
			    return a < b;
		    }

		    switch (sortType_) {

		    case 1:

			    if (left->GetLevel() != right->GetLevel()) {

				    return left->GetLevel() > right->GetLevel();
			    }

			    break;

		    case 2:

			    if (left->GetRarity() != right->GetRarity()) {

				    return left->GetRarity() > right->GetRarity();
			    }

			    break;

		    case 3:

			    if (left->GetName() != right->GetName()) {

				    return left->GetName() < right->GetName();
			    }

			    break;

		    case 4:

			    if (left->IsLocked() != right->IsLocked()) {

				    return left->IsLocked();
			    }

			    break;
		    }

		    return a < b;
	    });

	if (equipmentIDs_.empty()) {

		selectedIndex_ = 0;

		selectedID_ = 0;

		return;
	}

	const auto it = std::find(equipmentIDs_.begin(), equipmentIDs_.end(), selectedID_);

	if (it != equipmentIDs_.end()) {

		selectedIndex_ = static_cast<int>(std::distance(equipmentIDs_.begin(), it));
	}

	selectedIndex_ = std::clamp(selectedIndex_, 0, static_cast<int>(equipmentIDs_.size()) - 1);

	selectedID_ = equipmentIDs_[selectedIndex_];
}
void CharacterDisplayEquip::ApplyChange(Team& team) {

	auto& gameData = GameData::GetInstance();

	// ステータス再計算
	team.ConfirmComposition();

	// セーブ要求
	gameData.RequestSave();

	// セーブ実行
	if (!gameData.Save()) {

		message_ = U"セーブに失敗しました";
	}

	// 装備一覧更新
	RefreshList();
}
void CharacterDisplayEquip::UpdateSlotInput(Team& team) {

	auto* input = Input::GetInstance();

	auto& gameData = GameData::GetInstance();

	auto& manager = gameData.GetEquipmentManager();

	constexpr int keys[5] = {DIK_1, DIK_2, DIK_3, DIK_4, DIK_5};

	for (int i = 0; i < 5; ++i) {

		if (input->TriggerKey(keys[i])) {

			selectedType_ = static_cast<EquipmentTypes>(i);

			message_.clear();
		}
	}

	selectedID_ = manager.GetEquippedID(characterName_, selectedType_);

	if (input->TriggerKey(DIK_RETURN)) {

		state_ = EquipmentMenuState::List;

		selectedIndex_ = 0;

		RefreshList();

		return;
	}

	if (input->TriggerKey(DIK_X)) {

		if (manager.UnEquip(characterName_, selectedType_)) {

			message_ = U"装備を解除しました";

			ApplyChange(team);

			selectedID_ = 0;
		}

		return;
	}

	if (input->TriggerKey(DIK_U) && selectedID_ != 0) {

		state_ = EquipmentMenuState::Upgrade;

		return;
	}

	if (input->TriggerKey(DIK_I)) {

		state_ = EquipmentMenuState::Items;
	}
}
void CharacterDisplayEquip::UpdateListInput(Team& team) {

	auto* input = Input::GetInstance();

	auto& gameData = GameData::GetInstance();

	auto& manager = gameData.GetEquipmentManager();

	const auto& bag = gameData.GetBag();

	if (input->TriggerKey(DIK_TAB)) {

		sortType_ = (sortType_ + 1) % 5;

		RefreshList();
	}

	if (equipmentIDs_.empty()) {
		return;
	}

	const int count = static_cast<int>(equipmentIDs_.size());

	if (input->TriggerKey(DIK_UP)) {

		selectedIndex_ = (selectedIndex_ + count - 1) % count;

		message_.clear();
	}

	if (input->TriggerKey(DIK_DOWN)) {

		selectedIndex_ = (selectedIndex_ + 1) % count;

		message_.clear();
	}

	selectedID_ = equipmentIDs_[selectedIndex_];

	const auto* equipment = bag.GetEquipment(selectedID_);

	if (!equipment) {

		RefreshList();

		return;
	}

	if (input->TriggerKey(DIK_RETURN)) {

		const auto owner = manager.GetEquipmentOwner(selectedID_);

		if (owner) {

			if (*owner == characterName_) {

				message_ = U"装備中です";

				return;
			}

			exchangeOwner_ = *owner;

			state_ = EquipmentMenuState::ConfirmEquip;

			return;
		}

		if (manager.Equip(characterName_, selectedID_)) {

			message_ = U"装備しました";

			ApplyChange(team);
		}

		return;
	}

	if (input->TriggerKey(DIK_X)) {

		if (manager.GetEquippedID(characterName_, selectedType_) == selectedID_) {

			if (manager.UnEquip(characterName_, selectedType_)) {

				message_ = U"装備を解除しました";

				ApplyChange(team);
			}
		}

		return;
	}

	if (input->TriggerKey(DIK_U)) {

		state_ = EquipmentMenuState::Upgrade;

		return;
	}

	if (input->TriggerKey(DIK_L)) {

		const bool locked = !equipment->IsLocked();

		if (gameData.SetEquipmentLocked(selectedID_, locked)) {

			message_ = locked ? U"ロックしました" : U"ロックを解除しました";

			ApplyChange(team);
		}

		return;
	}

	if (input->TriggerKey(DIK_DELETE)) {

		if (manager.isEquipped(selectedID_)) {

			message_ = U"装備中のため削除できません";

			return;
		}

		if (equipment->IsLocked()) {

			message_ = U"ロックされています";

			return;
		}

		state_ = EquipmentMenuState::ConfirmDelete;
	}
}
void CharacterDisplayEquip::UpdateUpgradeInput(Team& team) {

	auto* input = Input::GetInstance();

	auto& gameData = GameData::GetInstance();

	const auto& bag = gameData.GetBag();

	const auto* equipment = bag.GetEquipment(selectedID_);

	if (!equipment) {

		state_ = EquipmentMenuState::List;

		RefreshList();

		return;
	}

	if (!input->TriggerKey(DIK_RETURN)) {
		return;
	}

	if (equipment->GetLevel() >= BaseEquipment::kMaxLevel) {

		message_ = U"最大レベルです";

		return;
	}

	if (!bag.HasItem(ItemID::EquipmentMaterial, 1) || !bag.HasItem(ItemID::Coin, 100)) {

		message_ = U"素材またはコインが不足しています";

		return;
	}

	if (gameData.UpgradeEquipment(selectedID_)) {

		message_ = U"強化成功！ Lv." + DB::ToText(static_cast<float>(equipment->GetLevel()));

		ApplyChange(team);
	}
}
void CharacterDisplayEquip::UpdateConfirmInput(Team& team) {

	auto* input = Input::GetInstance();

	if (!input->TriggerKey(DIK_RETURN)) {
		return;
	}

	auto& gameData = GameData::GetInstance();

	auto& manager = gameData.GetEquipmentManager();

	bool success = false;

	if (state_ == EquipmentMenuState::ConfirmEquip) {

		success = manager.TransferEquipment(characterName_, selectedID_, exchangeOwner_);

		message_ = success ? U"装備を交換しました" : U"装備の交換に失敗しました";

		exchangeOwner_.clear();
	}

	else if (state_ == EquipmentMenuState::ConfirmDelete) {

		success = gameData.RemoveEquipment(selectedID_);

		message_ = success ? U"装備を削除しました" : U"削除できません";

		if (success) {
			selectedID_ = 0;
		}
	}

	state_ = EquipmentMenuState::List;

	if (success) {
		ApplyChange(team);
	} else {
		RefreshList();
	}
}
void CharacterDisplayEquip::UpdateEquipmentUI(Team& team, const std::string& characterName) {

	InitializeTexts();

	consumedBack_ = false;

	if (characterName_ != characterName) {

		characterName_ = characterName;

		ResetMenu();
	}

	auto& gameData = GameData::GetInstance();
	if (gameData.IsSaveBlocked()) {

		message_ = U"セーブデータを読み込めませんでした";

		RefreshTexts();

		return;
	}


	if (PlayCommand::GetInstance()->GetESCAPE() && IsSubMenuOpen()) {

		consumedBack_ = true;

		if (state_ == EquipmentMenuState::List || state_ == EquipmentMenuState::Items) {

			state_ = EquipmentMenuState::Slot;

			selectedID_ = gameData.GetEquipmentManager().GetEquippedID(characterName_, selectedType_);

		} else {

			state_ = EquipmentMenuState::List;

			RefreshList();
		}

		message_.clear();

		RefreshTexts();

		return;
	}

	switch (state_) {

	case EquipmentMenuState::Slot:

		UpdateSlotInput(team);

		break;

	case EquipmentMenuState::List:

		UpdateListInput(team);

		break;

	case EquipmentMenuState::Upgrade:

		UpdateUpgradeInput(team);

		break;

	case EquipmentMenuState::ConfirmEquip:

	case EquipmentMenuState::ConfirmDelete:

		UpdateConfirmInput(team);

		break;

	case EquipmentMenuState::Items:

		break;
	}

	RefreshTexts();
}
void CharacterDisplayEquip::RefreshTexts() {

	const auto& gameData = GameData::GetInstance();

	const auto& bag = gameData.GetBag();

	const auto& manager = gameData.GetEquipmentManager();

	for (auto& text : slotTexts_) {
		SetText(text, U"");
	}

	for (auto& text : listTexts_) {
		SetText(text, U"");
	}

	for (auto& text : detailTexts_) {
		SetText(text, U"");
	}

	std::u32string guide;

	// 5部位表示
	if (state_ == EquipmentMenuState::Slot) {

		for (int i = 0; i < 5; ++i) {

			const auto type = static_cast<EquipmentTypes>(i);

			const auto id = manager.GetEquippedID(characterName_, type);

			const auto* equipment = bag.GetEquipment(id);

			std::u32string text = type == selectedType_ ? U"▶ " : U"   ";

			text += DB::GetTypeName(type);

			text += U"  ";

			if (equipment) {

				text += DB::GetName(equipment->GetName());

				text += U" Lv.";

				text += DB::ToText(static_cast<float>(equipment->GetLevel()));

			} else {

				text += U"未装備";
			}

			SetText(slotTexts_[i], text);
		}

		guide = U"1～5 部位  Enter 一覧  X 解除  U 強化  I バッグ";
	}

	// 通常アイテム一覧
	else if (state_ == EquipmentMenuState::Items) {

		constexpr std::array<ItemID, 4> ids = {

		    ItemID::Potion, ItemID::EquipmentMaterial, ItemID::CharacterMaterial, ItemID::Coin};

		for (std::size_t i = 0; i < ids.size(); ++i) {

			SetText(
			    listTexts_[i],

			    ItemDatabase::GetName(ids[i]) + U"  ×" + DB::ToText(static_cast<float>(bag.GetItemCount(ids[i]))));
		}

		guide = U"Esc 戻る";
	}

	// 装備一覧
	else {

		const int first = (selectedIndex_ / kVisibleCount) * kVisibleCount;

		for (int i = 0; i < kVisibleCount; ++i) {

			const int index = first + i;

			if (index >= static_cast<int>(equipmentIDs_.size())) {
				break;
			}

			const auto id = equipmentIDs_[index];

			const auto* equipment = bag.GetEquipment(id);

			if (!equipment) {
				continue;
			}

			std::u32string text = index == selectedIndex_ ? U"▶ " : U"   ";

			text += DB::GetName(equipment->GetName());

			text += U" Lv.";

			text += DB::ToText(static_cast<float>(equipment->GetLevel()));

			if (equipment->IsLocked()) {
				text += U" [鍵]";
			}

			const auto owner = manager.GetEquipmentOwner(id);

			if (owner) {

				text += U" " + DB::ToText(*owner);
			}

			SetText(listTexts_[i], text);
		}

		if (equipmentIDs_.empty()) {

			SetText(listTexts_[0], U"装備がありません");
		}

		guide = U"上下 選択  Enter 装備  U 強化  L 鍵  Del 削除  Tab 並替";
	}

	// 装備詳細
	const auto* equipment = bag.GetEquipment(selectedID_);

	if (equipment && state_ != EquipmentMenuState::Items) {

		SetText(detailTexts_[0], DB::GetName(equipment->GetName()));

		SetText(detailTexts_[1], DB::GetTypeName(equipment->GetType()));

		SetText(detailTexts_[2], std::u32string(equipment->GetRarity(), U'★'));

		SetText(detailTexts_[3], U"Lv." + DB::ToText(static_cast<float>(equipment->GetLevel())) + U" / 20");

		SetText(detailTexts_[4], DB::GetParameterText(equipment->GetFinalMainParameter()));

		const auto& subs = equipment->GetSubParameters();

		for (std::size_t i = 0; i < subs.size(); ++i) {

			SetText(detailTexts_[5 + i], DB::GetParameterText(subs[i]));
		}

		const auto name = equipment->GetName();

		const int count = manager.GetSetCount(characterName_, name);

		SetText(
		    detailTexts_[9],

		    DB::GetName(name) + U"  " + DB::ToText(static_cast<float>(count)) + U" / 5");

		SetText(
		    detailTexts_[10],

		    std::u32string(count >= 2 ? U"[有効] " : U"[未発動] ") + DB::GetSetDescription(name, 2));

		SetText(
		    detailTexts_[11],

		    std::u32string(count >= 4 ? U"[有効] " : U"[未発動] ") + DB::GetSetDescription(name, 4));

		const auto owner = manager.GetEquipmentOwner(selectedID_);

		SetText(
		    detailTexts_[12],

		    owner ? U"装備中  " + DB::ToText(*owner) : U"未装備");

		SetText(
		    detailTexts_[13],

		    equipment->IsLocked() ? U"ロック中" : U"");
	}

	std::u32string displayMessage = message_;

	if (state_ == EquipmentMenuState::Upgrade) {

		guide = U"Enter 強化  素材1個  100コイン  Esc 戻る";

		if (equipment) {

			const int level = equipment->GetLevel();

			SetText(listTexts_[0], U"装備強化");

			SetText(
			    listTexts_[1],

			    U"Lv." + DB::ToText(static_cast<float>(level)) + U" → Lv." + DB::ToText(static_cast<float>((std::min)(level + 1, BaseEquipment::kMaxLevel))));

			auto next = equipment->GetFinalMainParameter();

			if (level < BaseEquipment::kMaxLevel) {

				next.initialValue_ += equipment->GetMainGrowth();
			}

			SetText(listTexts_[2], U"強化後 " + DB::GetParameterText(next));

			SetText(
			    listTexts_[3],

			    U"所持素材 " + DB::ToText(static_cast<float>(bag.GetItemCount(ItemID::EquipmentMaterial))));

			SetText(
			    listTexts_[4],

			    U"所持コイン " + DB::ToText(static_cast<float>(bag.GetItemCount(ItemID::Coin))));

			for (int i = 5; i < 10; ++i) {

				SetText(listTexts_[i], U"");
			}
		}
	}

	if (state_ == EquipmentMenuState::ConfirmEquip) {

		displayMessage = DB::ToText(exchangeOwner_) + U" の装備と交換しますか？";

		guide = U"Enter はい    Esc いいえ";
	}

	if (state_ == EquipmentMenuState::ConfirmDelete) {

		displayMessage = U"この装備を削除しますか？";

		guide = U"Enter 削除    Esc キャンセル";
	}

	SetText(guideText_, guide);

	SetText(messageText_, displayMessage);

	hasDisplayData_ = true;
}
void CharacterDisplayEquip::DrawEquipmentUI() {

	if (!textInitialized_ || !hasDisplayData_) {
		return;
	}

	SpriteCommon::GetInstance()->DrawCommonFont();

	if (state_ == EquipmentMenuState::Slot) {

		for (auto& text : slotTexts_) {
			text.Draw();
		}

	} else {

		for (auto& text : listTexts_) {
			text.Draw();
		}
	}

	for (auto& text : detailTexts_) {
		text.Draw();
	}

	guideText_.Draw();

	messageText_.Draw();
}