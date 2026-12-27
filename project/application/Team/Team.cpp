#define NOMINMAX
#include "Team.h"
#include "Object/Characters/Base/CharacterParameterLoader.h"
#include "Object/Characters/Playable/Individual/Arte/Arte.h"
#include "Object/Characters/Playable/Individual/Mei/Mei.h"
#include "Object/Characters/Playable/Individual/Sizuku/Sizuku.h"
#include "Object/Characters/Playable/Individual/Yuzuki/Yuzuki.h"
#include "PlayCommand/PlayCommand.h"
#include "GameData/GameData.h"
#include "Object/Characters/Base/ParameterCalculator.h"
#include "StringUtility.h"
#include "TextureManager.h"
#include <algorithm>
#include <cmath>

namespace {
std::u32string ToU32String(const std::string& utf8String) {
	const std::wstring wideString = StringUtility::ConvertString_(utf8String);
	return std::u32string(wideString.begin(), wideString.end());
}
} // namespace

void Team::Initialize() {
	const uint32_t sizukuIconHandle = TextureManager::GetInstance()->GetTextureIndexByfilePath("Resources/2d/Character/Icon/Sizuku.png");
	const uint32_t meiIconHandle = TextureManager::GetInstance()->GetTextureIndexByfilePath("Resources/2d/Character/Icon/Mei.png");
	const uint32_t arteIconHandle = TextureManager::GetInstance()->GetTextureIndexByfilePath("Resources/2d/Character/Icon/Arte.png");
	const uint32_t yuzukiIconHandle = TextureManager::GetInstance()->GetTextureIndexByfilePath("Resources/2d/Character/Icon/Yuzuki.png");

	ownedCharacters_.clear();
	ownedCharacterIconHandles_.clear();
	ownedCharacterDisplayNames_.clear();
	ownedCharacters_.push_back(std::make_unique<Sizuku>());
	ownedCharacterIconHandles_.push_back(sizukuIconHandle);
	ownedCharacters_.push_back(std::make_unique<Mei>());
	ownedCharacterIconHandles_.push_back(meiIconHandle);
	ownedCharacters_.push_back(std::make_unique<Arte>());
	ownedCharacterIconHandles_.push_back(arteIconHandle);
	ownedCharacters_.push_back(std::make_unique<Yuzuki>());
	ownedCharacterIconHandles_.push_back(yuzukiIconHandle);

	ownedCharacterDisplayNames_.reserve(ownedCharacters_.size());
	for (auto& character : ownedCharacters_) {
		character->Initialize();
		BaseParameter baseParameter{};
		Parameter parameter{};
		int reinforcementAmount = 0;
		if (CharacterParameterLoader::LoadCurrentParameters(character->GetRomanizationName(), baseParameter, parameter, reinforcementAmount)) {
			character->SetBaseParameter(baseParameter);
			character->SetParameter(parameter);
			character->SetReinforcementAmount(reinforcementAmount);
		}
		ownedCharacterDisplayNames_.push_back(ToU32String(character->GetName()));
	}

	teamMemberCharacterIndices_.fill(-1);
	occupiedSlots_.fill(false);
	memberHP_.fill(0);
	memberHPMax_.fill(0);
	if (!ownedCharacterIconHandles_.empty()) {
		occupiedSlots_[0] = true;
		teamMemberCharacterIndices_[0] = 0;
		memberHPMax_[0] = std::max(1, static_cast<int>(std::ceil(ownedCharacters_[0]->GetParameter().HP)));
		memberHP_[0] = memberHPMax_[0];
	}
	//if (ownedCharacterIconHandles_.size() >= 2) {
	//	occupiedSlots_[1] = true;
	//	teamMemberCharacterIndices_[1] = 1;
	//	memberHPMax_[1] = std::max(1, static_cast<int>(std::ceil(ownedCharacters_[1]->GetParameter().HP)));
	//	memberHP_[1] = memberHPMax_[1];
	//}
	activeSlotIndex_ = 0;
	characterSwitchTriggered_ = false;
	ConfirmComposition();
}

void Team::Update() {
	const bool characterChangeCommands[kMaxMembersCount] = {
	    PlayCommand::GetInstance()->GetCharacterChange1(),
	    PlayCommand::GetInstance()->GetCharacterChange2(),
	    PlayCommand::GetInstance()->GetCharacterChange3(),
	    PlayCommand::GetInstance()->GetCharacterChange4(),
	};

	for (int i = 0; i < kMaxMembersCount; ++i) {
		if (characterChangeCommands[i] && occupiedSlots_[i] && GetIsMemberAlive(i)) {
			SetActiveSlot(i);
		}
	}
}

bool Team::GetHasMember(int slotIndex) const {
	if (slotIndex < 0 || slotIndex >= kMaxMembersCount) {
		return false;
	}
	return occupiedSlots_[slotIndex];
}

int Team::GetMemberCharacterIndex(int slotIndex) const {
	if (slotIndex < 0 || slotIndex >= kMaxMembersCount) {
		return -1;
	}
	return teamMemberCharacterIndices_[slotIndex];
}

uint32_t Team::GetOwnedCharacterIconHandle(int characterIndex) const {
	if (characterIndex < 0 || characterIndex >= static_cast<int>(ownedCharacterIconHandles_.size())) {
		return 0;
	}
	return ownedCharacterIconHandles_[characterIndex];
}

void Team::AssignCharacterToSlot(int slotIndex, int characterIndex) {
	if (slotIndex < 0 || slotIndex >= kMaxMembersCount) {
		return;
	}
	if (characterIndex < 0 || characterIndex >= static_cast<int>(ownedCharacterIconHandles_.size())) {
		return;
	}
	for (int i = 0; i < kMaxMembersCount; ++i) {
		if (occupiedSlots_[i] && teamMemberCharacterIndices_[i] == characterIndex && !GetIsMemberAlive(i)) {
			return;
		}
	}
	const int previousActiveCharacterIndex = GetMemberCharacterIndex(activeSlotIndex_);
	occupiedSlots_[slotIndex] = true;
	activeSlotIndex_ = slotIndex;
	teamMemberCharacterIndices_[slotIndex] = characterIndex;
	memberHPMax_[slotIndex] = std::max(1, static_cast<int>(std::ceil(ownedCharacters_[characterIndex]->GetParameter().HP)));
	memberHP_[slotIndex] = memberHPMax_[slotIndex];
	if (previousActiveCharacterIndex != characterIndex) {
		characterSwitchTriggered_ = true;
	}
}

void Team::SetActiveSlot(int slotIndex) {
	if (slotIndex < 0 || slotIndex >= kMaxMembersCount || !occupiedSlots_[slotIndex] || !GetIsMemberAlive(slotIndex)) {
		return;
	}
	if (activeSlotIndex_ != slotIndex) {
		characterSwitchTriggered_ = true;
	}
	activeSlotIndex_ = slotIndex;
}

bool Team::ConsumeCharacterSwitchTriggered() {
	const bool triggered = characterSwitchTriggered_;
	characterSwitchTriggered_ = false;
	return triggered;
}

const std::u32string& Team::GetCharacterNameByIndex(int characterIndex) const {
	static const std::u32string kEmptyName = U"";
	if (characterIndex < 0 || characterIndex >= static_cast<int>(ownedCharacterDisplayNames_.size())) {
		return kEmptyName;
	}
	return ownedCharacterDisplayNames_[characterIndex];
}

std::string Team::GetPlayableNameByIndex(int characterIndex) const {
	if (characterIndex < 0 || characterIndex >= static_cast<int>(ownedCharacters_.size())) {
		return "Sizuku";
	}
	if (!ownedCharacters_[characterIndex]) {
		return "Sizuku";
	}
	const std::string& playableName = ownedCharacters_[characterIndex]->GetRomanizationName();
	return playableName.empty() ? "Sizuku" : playableName;
}

std::string Team::GetActiveCharacterName() const {
	if (activeSlotIndex_ < 0 || activeSlotIndex_ >= kMaxMembersCount) {
		return "Sizuku";
	}
	if (!occupiedSlots_[activeSlotIndex_]) {
		return "Sizuku";
	}
	return GetPlayableNameByIndex(teamMemberCharacterIndices_[activeSlotIndex_]);
}

void Team::DamageActiveCharacter(int amount) {
	if (activeSlotIndex_ < 0 || activeSlotIndex_ >= kMaxMembersCount || !occupiedSlots_[activeSlotIndex_]) {
		return;
	}
	memberHP_[activeSlotIndex_] = std::max(0, memberHP_[activeSlotIndex_] - std::max(0, amount));
}

bool Team::HealTeamBySizukuImaginarySpecial() {
	if (ownedCharacters_.empty() || !ownedCharacters_[0]) {
		return false;
	}

	const Parameter sizukuParameter = GetCharacterParameter(0);
	const float healingMultiplier = 1.0f + std::max(0.0f, sizukuParameter.HealingEffect) / 100.0f;
	const int healAmount = std::max(0, static_cast<int>(std::ceil(sizukuParameter.HP * 0.2f * healingMultiplier)));
	bool healedAnyMember = false;
	for (int i = 0; i < kMaxMembersCount; ++i) {
		if (!occupiedSlots_[i] || memberHP_[i] <= 0 || memberHP_[i] >= memberHPMax_[i]) {
			continue;
		}
		const int previousHP = memberHP_[i];
		memberHP_[i] = std::min(memberHPMax_[i], memberHP_[i] + healAmount);
		healedAnyMember |= memberHP_[i] > previousHP;
	}
	return healedAnyMember;
}
bool Team::GetIsActiveCharacterAlive() const { return GetActiveCharacterHP() > 0; }

bool Team::GetIsMemberAlive(int slotIndex) const { return GetMemberHP(slotIndex) > 0; }

bool Team::GetAreAllMembersDead() const {
	for (int i = 0; i < kMaxMembersCount; ++i) {
		if (occupiedSlots_[i] && memberHP_[i] > 0) {
			return false;
		}
	}
	return true;
}

bool Team::SwitchToNextAliveMember() {
	for (int offset = 1; offset <= kMaxMembersCount; ++offset) {
		const int nextSlotIndex = (activeSlotIndex_ + offset) % kMaxMembersCount;
		if (occupiedSlots_[nextSlotIndex] && GetIsMemberAlive(nextSlotIndex)) {
			SetActiveSlot(nextSlotIndex);
			return true;
		}
	}
	return false;
}

int Team::GetActiveCharacterHP() const { return GetMemberHP(activeSlotIndex_); }

int Team::GetActiveCharacterHPMax() const { return GetMemberHPMax(activeSlotIndex_); }

int Team::GetMemberHP(int slotIndex) const {
	if (slotIndex < 0 || slotIndex >= kMaxMembersCount || !occupiedSlots_[slotIndex]) {
		return 0;
	}
	return memberHP_[slotIndex];
}

int Team::GetMemberHPMax(int slotIndex) const {
	if (slotIndex < 0 || slotIndex >= kMaxMembersCount || !occupiedSlots_[slotIndex]) {
		return 0;
	}
	return memberHPMax_[slotIndex];
}
Attribute Team::GetActiveMemberAttribute() const {
	if (!GetHasMember(activeSlotIndex_)) {
		return Attribute::None;
	}

	const int characterIndex = teamMemberCharacterIndices_[activeSlotIndex_];
	return ownedCharacters_[characterIndex]->GetAttribute();
}

void Team::SetActiveMemberAttribute(Attribute attribute) {
	if (!GetHasMember(activeSlotIndex_)) {
		return;
	}

	const int characterIndex = teamMemberCharacterIndices_[activeSlotIndex_];
	ownedCharacters_[characterIndex]->SetAttribute(attribute);
}

void Team::AddActiveMemberSpecialGauge(float addValue) {

	if (!GetHasMember(activeSlotIndex_)) {
		return;
	}

	const int characterIndex = teamMemberCharacterIndices_[activeSlotIndex_];
	ownedCharacters_[characterIndex]->AddSpecialGauge(addValue);
}

void Team::ConfirmComposition() {
	constexpr auto kFirstElement = static_cast<std::size_t>(Attribute::Fire);
	constexpr auto kElementEnd = static_cast<std::size_t>(Attribute::MAXATTRIBUTE);
	std::array<int, kElementEnd> attributeCounts{};

	int occupiedCount = 0;
	int distinctAttributeCount = 0;

	for (int slot = 0; slot < kMaxMembersCount; ++slot) {
		if (!occupiedSlots_[slot]) {
			continue;
		}

		++occupiedCount;
		const int characterIndex = teamMemberCharacterIndices_[slot];
		const auto previousSlotsEnd = teamMemberCharacterIndices_.begin() + slot;
		if (std::find(teamMemberCharacterIndices_.begin(), previousSlotsEnd, characterIndex) != previousSlotsEnd) {
			continue;
		}

		const auto attributeIndex = static_cast<std::size_t>(ownedCharacters_[characterIndex]->GetAttribute());
		if (attributeIndex >= kFirstElement && attributeIndex < kElementEnd) {
			if (++attributeCounts[attributeIndex] == 1) {
				++distinctAttributeCount;
			}
		}
	}

	const auto hasPair = [&attributeCounts](Attribute attribute) { return attributeCounts[static_cast<std::size_t>(attribute)] >= 2; };

	const float attackMultiplier = hasPair(Attribute::Fire) ? 1.20f : 1.0f;
	const int hpPercent = hasPair(Attribute::Ice) ? 110 : 100;
	const float criticalRateBonus = hasPair(Attribute::Thunder) ? 0.05f : 0.0f;
	moveSpeedMultiplier_ = hasPair(Attribute::Wind) ? 1.10f : 1.0f;

	const int affinityPairCount = static_cast<int>(hasPair(Attribute::Imaginary)) + static_cast<int>(hasPair(Attribute::Quantum));
	const float affinityMultiplier = 1.0f + 0.10f * affinityPairCount;

	const bool allAttributesDifferent = occupiedCount >= 2 && distinctAttributeCount == occupiedCount;

	for (int slot = 0; slot < kMaxMembersCount; ++slot) {
		if (!occupiedSlots_[slot]) {
			confirmedBaseParameters_[slot] = {};
			confirmedCombatParameters_[slot] = {};
			continue;
		}

const int characterIndex = teamMemberCharacterIndices_[slot];

		const auto& character = *ownedCharacters_[characterIndex];

		// 基礎能力
		BaseParameter base = character.GetBaseParameter();

		// 装備込み能力
		Parameter combat = GetCharacterParameter(characterIndex);

		base.Attack *= attackMultiplier;
		combat.Attack *= attackMultiplier;
		combat.Speed *= moveSpeedMultiplier_;
		combat.CriticalRate += criticalRateBonus;
		combat.AttributeAffinity *= affinityMultiplier;

		if (allAttributesDifferent) {
			for (std::size_t index = kFirstElement; index < kElementEnd; ++index) {
				combat.AttributeDamageRate[index] += 0.10f;
			}
		}

		const double boostedHP = static_cast<double>(combat.HP) * hpPercent / 100.0;
		const int newMaxHP = std::max(1, static_cast<int>(std::ceil(boostedHP)));
		const bool wasAtFullHP = memberHP_[slot] > 0 && memberHP_[slot] == memberHPMax_[slot];

		memberHPMax_[slot] = newMaxHP;
		memberHP_[slot] = wasAtFullHP ? newMaxHP : std::min(memberHP_[slot], newMaxHP);
		combat.HP = static_cast<float>(newMaxHP);

		confirmedBaseParameters_[slot] = base;
		confirmedCombatParameters_[slot] = combat;
	}
}
Parameter Team::GetCharacterParameter(int characterIndex) const {

	// 範囲チェック
	if (characterIndex < 0 || characterIndex >= static_cast<int>(ownedCharacters_.size())) {

		return {};
	}

	const auto& character = ownedCharacters_[characterIndex];

	if (!character) {
		return {};
	}

	// ゲームデータ取得
	const auto& gameData = GameData::GetInstance();

	const auto& bag = gameData.GetBag();

	const auto& equipmentManager = gameData.GetEquipmentManager();

	// キャラクターの内部名
	const auto& name = character->GetRomanizationName();

	// 装備補正の取得
	EquipmentBonus bonus = ParameterCalculator::CalculateEquipmentBonus(name, equipmentManager, bag);

	// 最終能力値の計算
	return ParameterCalculator::Calculate(character->GetBaseParameter(), character->GetParameter(), bonus);
}